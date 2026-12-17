#include "NovaUI3/Architecture/AspectPipeline.h"

#include <algorithm>
#include <chrono>
#include <exception>

namespace novaui3::arch {

void AspectPipeline::AddAspect(std::shared_ptr<IAspectInterceptor> aspect) {
    if (!aspect) return;
    m_aspects.push_back(std::move(aspect));
    std::stable_sort(m_aspects.begin(), m_aspects.end(), [](const auto& a, const auto& b) {
        return a->Order() < b->Order();
    });
}

void AspectPipeline::Clear() {
    m_aspects.clear();
}

void AspectPipeline::Execute(
    InvocationContext& ctx,
    const std::function<void(InvocationContext&)>& target) const {
    std::vector<IAspectInterceptor*> chain;
    chain.reserve(m_aspects.size());
    for (const auto& aspect : m_aspects) {
        if (aspect && aspect->Matches(ctx)) {
            chain.push_back(aspect.get());
        }
    }

    size_t index = 0;
    std::function<void()> next = [&]() {
        if (ctx.cancelled) return;
        if (index < chain.size()) {
            IAspectInterceptor* current = chain[index++];
            current->Invoke(ctx, next);
        } else if (target) {
            try {
                target(ctx);
            } catch (const std::exception& ex) {
                ctx.succeeded = false;
                ctx.errorMessage = ex.what();
            } catch (...) {
                ctx.succeeded = false;
                ctx.errorMessage = "Unknown exception";
            }
        }
    };
    next();
}

void TimingAspect::Invoke(InvocationContext& ctx, const std::function<void()>& proceed) {
    const auto t0 = std::chrono::steady_clock::now();
    proceed();
    const auto t1 = std::chrono::steady_clock::now();
    ctx.elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
}

bool TraceLogAspect::Matches(const InvocationContext& ctx) const {
    if (m_prefixFilter.empty()) return true;
    return ctx.targetName.rfind(m_prefixFilter, 0) == 0;
}

void TraceLogAspect::Invoke(InvocationContext& ctx, const std::function<void()>& proceed) {
    m_entries.push_back("BEFORE:" + ctx.targetName + "." + ctx.methodName);
    proceed();
    if (ctx.cancelled) {
        m_entries.push_back("CANCELLED:" + ctx.targetName + "." + ctx.methodName);
    } else if (!ctx.succeeded) {
        m_entries.push_back("ERROR:" + ctx.targetName + "." + ctx.methodName + ":" + ctx.errorMessage);
    } else {
        m_entries.push_back("AFTER:" + ctx.targetName + "." + ctx.methodName);
    }
}

} // namespace novaui3::arch
