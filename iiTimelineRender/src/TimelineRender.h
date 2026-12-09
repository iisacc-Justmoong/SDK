#pragma once

#include <iiTimelineRender/Export.h>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace iiTimelineRender {
/// A nonempty half-open range of nonnegative frames in caller-selected timebase.
struct FrameRange {
    std::int64_t begin = 0;
    std::int64_t end = 0;
    bool operator==(const FrameRange&) const = default;
};
/// A derived-output token; it is never interpreted as a filesystem path.
struct FrameArtifact {
    std::int64_t frame = 0;
    std::string artifact;
    bool operator==(const FrameArtifact&) const = default;
};
/// One reference to an app-owned derived artifact at a document revision.
struct CacheEntry {
    std::string document;
    std::string revision;
    std::string profile;
    std::int64_t frame = 0;
    std::string artifact;
    bool operator==(const CacheEntry&) const = default;
};
/// Caller-owned snapshot. The caller serializes all changes to one cache.
struct Cache {
    std::uint64_t generation = 0;
    std::vector<CacheEntry> entries;
    bool operator==(const Cache&) const = default;
};
/// A single workspace or selection. changed_ranges is complete when present;
/// without it no cross-revision reuse is permitted.
struct RenderRequest {
    std::string job;
    std::string document;
    std::string revision;
    std::string profile;
    FrameRange range;
    std::optional<std::string> parent_revision;
    std::optional<std::vector<FrameRange>> changed_ranges;
    bool operator==(const RenderRequest&) const = default;
};
/// Work returned to the external renderer; the cache generation prevents stale
/// commits. The current plan returned by cancel supersedes earlier copies.
struct RenderPlan {
    RenderRequest request;
    std::uint64_t cache_generation = 0;
    std::vector<FrameArtifact> reused;
    std::vector<std::int64_t> frames_to_render;
    bool cancelled = false;
    bool operator==(const RenderPlan&) const = default;
};
/// Cancellation returns replacement cache and plan values and derived tokens
/// to discard. The app adopts both and forwards cancellation to its renderer.
struct CancelResult {
    Cache cache;
    RenderPlan plan;
    std::vector<std::string> discard;
};
/// An invalidation filter. Omitted fields match all cached values for document.
struct InvalidationRequest {
    std::string document;
    std::optional<std::string> revision;
    std::optional<std::string> profile;
    std::optional<FrameRange> range;
};
/// A replacement cache and only the now-unreferenced derived output tokens.
struct InvalidationResult {
    Cache cache;
    std::vector<std::string> discard;
};

/// Computes deterministic reusable and missing frames without executing a
/// renderer. Throws for invalid values; no caller data or external state changes.
IITIMELINERENDER_EXPORT RenderPlan plan(const Cache& cache, const RenderRequest& request);
/// Atomically registers every requested fresh frame and reuse reference in a new
/// cache; rejects stale, cancelled, altered, incomplete or conflicting results.
IITIMELINERENDER_EXPORT Cache complete(const Cache& cache, const RenderPlan& work,
                                       const std::vector<FrameArtifact>& produced);
/// Marks the work cancelled and advances its current cache generation. Adopt the
/// returned values; call again with late outputs to obtain their disposal list.
IITIMELINERENDER_EXPORT CancelResult cancel(const Cache& cache, const RenderPlan& work,
                                             const std::vector<FrameArtifact>& produced);
/// Removes matching references and returns tokens only when no reference remains.
IITIMELINERENDER_EXPORT InvalidationResult invalidate(const Cache& cache,
                                                       const InvalidationRequest& request);
/// Removes all references, returning each formerly referenced derived token once.
IITIMELINERENDER_EXPORT InvalidationResult clear(const Cache& cache);
}
