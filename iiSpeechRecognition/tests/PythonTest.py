import iiSpeechRecognition as speech

audio = speech.Audio()
audio.sample_rate, audio.channels, audio.samples = 4, 1, [0.0] * 8
request = speech.Request()
request.job, request.backend, request.language, request.audio = "job", "backend", "ko", audio
job = speech.start(request)
response = speech.BackendResponse()
response.job, response.backend, response.success = "job", "backend", True
response.segments = [speech.Segment(0.0, 1.5, "안녕")]
try:
    speech.finish(job, response)
except ValueError:
    pass
else:
    raise AssertionError("alignment capability not checked")
response.time_aligned = True
finished = speech.finish(job, response)
assert finished.status == speech.Status.completed and finished.segments[0].text == "안녕"
stopped = speech.cancel(job)
assert stopped.status == speech.Status.cancelled
try:
    speech.finish(stopped, response)
except ValueError:
    pass
else:
    raise AssertionError("late result accepted")

assert not hasattr(speech, "recognize_whisper"), "external backend must not run inside the SDK module"
