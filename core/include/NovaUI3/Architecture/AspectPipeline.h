#pragma once

#include <any>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace novaui3::arch {

// AOP invocation context passed through every interceptor in the chain.
struct InvocationContext {
    std::string targetName;
    std::string methodName;
    std::any payload;
    std::any result;
    std::unordered_map<std::string, std::string> metadata;
    bool cancelled{false};
    bool succeeded{true};
    std::string errorMessage;
    double elapsedMs{0.0};
};

// Spring AOP MethodInterceptor equivalent (supports Before / Around / After / OnException).
class IAspectInterceptor {
public:
    virtual ~IAspectInterceptor() = default;
    [[nodiscard]] virtual const char* Name() const noexcept = 0;
    // Lower order runs outer-most (wraps higher-order interceptors).
    [[nodiscard]] virtual int Order() const noexcept { return 100; }
    // Pointcut predicate: return true if this aspect applies to the invocation.
    [[nodiscard]] virtual bool Matches(const InvocationContext& ctx) const {
        (void)ctx;
        return true;
    }
    // Call proceed() to continue to the next interceptor / target method.
    virtual void Invoke(InvocationContext& ctx, const std::function<void()>& proceed) = 0;
};

// Ordered AOP interceptor pipeline.
class AspectPipeline {
public:
    void AddAspect(std::shared_ptr<IAspectInterceptor> aspect);
    void Clear();
    [[nodiscard]] size_t Count() const noexcept { return m_aspects.size(); }

    void Execute(
        InvocationContext& ctx,
        const std::function<void(InvocationContext&)>& target) const;

private:
    std::vector<std::shared_ptr<IAspectInterceptor>> m_aspects;
};

// Built-in Aspect: records execution timing (elapsedMs).
class TimingAspect final : public IAspectInterceptor {
public:
    [[nodiscard]] const char* Name() const noexcept override { return "novaui.aspect.timing"; }
    [[nodiscard]] int Order() const noexcept override { return 10; }
    void Invoke(InvocationContext& ctx, const std::function<void()>& proceed) override;
};

// Built-in Aspect: records trace trail for observability and debugging.
class TraceLogAspect final : public IAspectInterceptor {
public:
    explicit TraceLogAspect(std::string prefixFilter = {}) : m_prefixFilter(std::move(prefixFilter)) {}

    [[nodiscard]] const char* Name() const noexcept override { return "novaui.aspect.trace"; }
    [[nodiscard]] int Order() const noexcept override { return 20; }
    [[nodiscard]] bool Matches(const InvocationContext& ctx) const override;
    void Invoke(InvocationContext& ctx, const std::function<void()>& proceed) override;

    [[nodiscard]] const std::vector<std::string>& Entries() const noexcept { return m_entries; }
    void ClearEntries() { m_entries.clear(); }

private:
    std::string m_prefixFilter;
    std::vector<std::string> m_entries;
};

} // namespace novaui3::arch
