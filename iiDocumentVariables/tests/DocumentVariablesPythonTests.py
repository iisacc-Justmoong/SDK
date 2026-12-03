import sys
sys.path.insert(0, sys.argv[1])
import iiDocumentVariables as dv

title = dv.Definition()
title.name, title.type = "title", dv.Type.text
binding = dv.Binding()
binding.variable, binding.target = "title", "layer:1"
entry = dv.Entry()
entry.variable, entry.value = "title", "Hello"
request = dv.Request()
request.revision, request.definitions, request.bindings, request.values = "r1", [title], [binding], [entry]
result = dv.apply(request)
assert result.error == dv.Error.none and result.assignments[0].value == "Hello"
assert result.assignments[0].target == "layer:1" and result.revision == "r1"
request.values = []
assert dv.apply(request).error == dv.Error.missing_value
request.missing = dv.MissingPolicy.keep_existing
result = dv.apply(request)
assert result.error == dv.Error.none and result.missing == ["title"] and not result.assignments

image = dv.ImageReference()
image.id = "asset:1"
entry.value = image
assert isinstance(entry.value, dv.ImageReference) and entry.value.id == "asset:1"
entry.value = True
assert entry.value is True
