import iiTimelineRender as timeline

import os
import sys
if sys.platform == "win32" and os.environ.get("IISDK_EXPECT_SHARED") == "1":
    import ctypes
    from pathlib import Path
    native = Path(timeline.__file__).with_name("iiTimelineRender.dll")
    assert native.is_file()
    ctypes.WinDLL(str(native))

request = timeline.RenderRequest()
request.job, request.document, request.revision, request.profile = "j1", "doc", "r1", "p"
request.range = timeline.FrameRange(0, 3)
cache = timeline.Cache()
work = timeline.plan(cache, request)
assert work.frames_to_render == [0, 1, 2]
cache = timeline.complete(cache, work, [timeline.FrameArtifact(i, f"a{i}") for i in work.frames_to_render])
request.job, request.revision, request.parent_revision = "j2", "r2", "r1"
request.changed_ranges = [timeline.FrameRange(1, 2)]
work = timeline.plan(cache, request)
assert work.frames_to_render == [1] and [x.frame for x in work.reused] == [0, 2]
cancelled = timeline.cancel(cache, work, [timeline.FrameArtifact(1, "temporary")])
assert cancelled.plan.cancelled and cancelled.discard == ["temporary"]
cache = cancelled.cache
try:
    timeline.complete(cache, work, [timeline.FrameArtifact(1, "b1")])
except ValueError:
    pass
else:
    raise AssertionError("stale plan accepted after cancellation")
try:
    timeline.complete(cache, cancelled.plan, [timeline.FrameArtifact(1, "b1")])
except ValueError:
    pass
else:
    raise AssertionError("cancelled result accepted")
request.job = "j3"
work = timeline.plan(cache, request)
cache = timeline.complete(cache, work, [timeline.FrameArtifact(1, "b1")])
assert len(timeline.clear(cache).discard) == 4
