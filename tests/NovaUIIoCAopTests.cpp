#include "NovaDiagnosticsPlugin/DiagnosticsPlugin.h"
#include "NovaUI3/Architecture/ApplicationContext.h"
#include "NovaUI3/Architecture/AspectPipeline.h"
#include "NovaUI3/Architecture/ServiceContainer.h"

#include <atomic>
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace novaui3::arch;
using namespace novaui3::plugins::diagnostics;

namespace {

struct ICounterService {
    virtual ~ICounterService() = default;
    virtual int Next() = 0;
};

class CounterServiceImpl final : public ICounterService, public IServiceLifecycle {
public:
    static inline int s_postConstructCount = 0;
    static inline int s_preDestroyCount = 0;

    void OnPostConstruct() override { ++s_postConstructCount; }
    void OnPreDestroy() override { ++s_preDestroyCount; }
    int Next() override { return ++m_val; }

private:
    int m_val{0};
};

struct IScopedSession {
    virtual ~IScopedSession() = default;
    virtual int SessionId() const = 0;
};

class ScopedSessionImpl final : public IScopedSession, public IServiceLifecycle {
public:
    static inline int s_nextId = 100;
    static inline int s_destroyed = 0;

    ScopedSessionImpl() : m_id(++s_nextId) {}
    void OnPreDestroy() override { ++s_destroyed; }
    int SessionId() const override { return m_id; }

private:
    int m_id{0};
};

struct ITransientToken {
    virtual ~ITransientToken() = default;
    virtual int Id() const = 0;
};

class TransientTokenImpl final : public ITransientToken {
public:
    static inline int s_seq = 0;
    TransientTokenImpl() : m_id(++s_seq) {}
    int Id() const override { return m_id; }

private:
    int m_id{0};
};

class GuardAspect final : public IAspectInterceptor {
public:
    [[nodiscard]] const char* Name() const noexcept override { return "test.guard"; }
    [[nodiscard]] int Order() const noexcept override { return 5; }
    [[nodiscard]] bool Matches(const InvocationContext& ctx) const override {
        return ctx.methodName == "BlockedOp";
    }
    void Invoke(InvocationContext& ctx, const std::function<void()>& proceed) override {
        ctx.cancelled = true;
        ctx.metadata["reason"] = "unauthorized";
        (void)proceed;
    }
};

void TestIoCDiLifetimes() {
    CounterServiceImpl::s_postConstructCount = 0;
    CounterServiceImpl::s_preDestroyCount = 0;
    ScopedSessionImpl::s_destroyed = 0;

    ServiceContainer container;
    container.AddSingleton<ICounterService>([](ServiceContainer&) {
        return std::make_shared<CounterServiceImpl>();
    });
    container.AddScoped<IScopedSession>([](ServiceContainer&, ServiceScope&) {
        return std::make_shared<ScopedSessionImpl>();
    });
    container.AddTransient<ITransientToken>([](ServiceContainer&) {
        return std::make_shared<TransientTokenImpl>();
    });

    // Singleton: same instance across resolutions, PostConstruct called once.
    auto c1 = container.Resolve<ICounterService>();
    auto c2 = container.Resolve<ICounterService>();
    assert(c1 != nullptr && c1.get() == c2.get());
    assert(c1->Next() == 1 && c2->Next() == 2);
    assert(CounterServiceImpl::s_postConstructCount == 1);

    // Transient: new instance every time.
    auto t1 = container.Resolve<ITransientToken>();
    auto t2 = container.Resolve<ITransientToken>();
    assert(t1->Id() != t2->Id());

    // Scoped: same within a scope, distinct across scopes, PreDestroy called on scope exit.
    {
        auto scopeA = container.CreateScope();
        auto sA1 = scopeA->Resolve<IScopedSession>();
        auto sA2 = scopeA->Resolve<IScopedSession>();
        assert(sA1.get() == sA2.get());

        auto scopeB = container.CreateScope();
        auto sB1 = scopeB->Resolve<IScopedSession>();
        assert(sA1->SessionId() != sB1->SessionId());
    }
    assert(ScopedSessionImpl::s_destroyed == 2);

    container.ShutdownSingletons();
    assert(CounterServiceImpl::s_preDestroyCount == 1);
}

void TestAopPipelineAndPluginAutoConfig() {
    ApplicationContext appCtx;
    DiagnosticsPlugin::WireInto(appCtx);
    auto trace = std::make_shared<TraceLogAspect>("OrderService");
    appCtx.AddAspect(trace);
    appCtx.AddAspect(std::make_shared<GuardAspect>());

    assert(appCtx.Start());

    // Plugin AutoConfiguration registered ITelemetryService automatically.
    auto telemetry = appCtx.Services().Resolve<ITelemetryService>();
    assert(telemetry != nullptr);
    assert(telemetry->LastValue("plugin.diagnostics.started") == 1.0);

    // Normal AOP invocation (Timing + Trace + Plugin Telemetry)
    auto okCtx = appCtx.Invoke("OrderService", "CreateOrder", [](InvocationContext& ctx) {
        ctx.result = 42;
    });
    assert(okCtx.succeeded && !okCtx.cancelled);
    assert(std::any_cast<int>(okCtx.result) == 42);
    assert(okCtx.elapsedMs >= 0.0);
    assert(trace->Entries().size() == 2);
    assert(trace->Entries()[0] == "BEFORE:OrderService.CreateOrder");
    assert(trace->Entries()[1] == "AFTER:OrderService.CreateOrder");
    assert(telemetry->MetricCount() >= 2);

    // Guard aspect short-circuit cancellation
    bool ranTarget = false;
    auto blockedCtx = appCtx.Invoke("OrderService", "BlockedOp", [&](InvocationContext&) {
        ranTarget = true;
    });
    assert(blockedCtx.cancelled);
    assert(!ranTarget);
    assert(blockedCtx.metadata["reason"] == "unauthorized");

    // Exception capture in AOP
    auto errCtx = appCtx.Invoke("OrderService", "FailOp", [](InvocationContext&) {
        throw std::runtime_error("db_timeout");
    });
    assert(!errCtx.succeeded);
    assert(errCtx.errorMessage == "db_timeout");

    appCtx.Shutdown();
    assert(!appCtx.IsStarted());
}

} // namespace

int main() {
    TestIoCDiLifetimes();
    TestAopPipelineAndPluginAutoConfig();
    std::cout << "[NovaUIIoCAopTests] ALL PASSED (IoC/DI Singleton+Scoped+Transient, AOP Pipeline, Isolated Plugin AutoConfig)\n";
    return 0;
}
