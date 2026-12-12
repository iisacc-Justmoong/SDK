import math
import iiAudioProcessing as audio

import os
import sys
if sys.platform == "win32" and os.environ.get("IISDK_EXPECT_SHARED") == "1":
    import ctypes
    from pathlib import Path
    native = Path(audio.__file__).with_name("iiAudioProcessing.dll")
    assert native.is_file()
    ctypes.WinDLL(str(native))

clip = audio.Clip()
clip.samples = [1.0, 1.0, 1.0]
clip.gain = 0.5
clip.fade_in_frames = 3
request = audio.MixRequest()
request.frames = 3
request.channels = 1
request.clips = [clip]
result = audio.mix(request)
assert result.samples == [0.0, 0.25, 0.5]
normal = audio.normalize_peak(result.samples, 1.0)
assert normal.samples == [0.0, 0.5, 1.0] and normal.gain == 2.0
try:
    audio.normalize_peak([math.nan], 0.5)
except ValueError:
    pass
else:
    raise AssertionError("nonfinite samples were accepted")
