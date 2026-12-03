"""The caller handles all external decisions and storage effects."""
import ii_document_session as document

session = document.Session()
entry = document.Document()
entry.id, entry.path, entry.dirty = "document-1", "/artwork", True
request = document.Request()
request.operation, request.document = document.Operation.OPEN, entry
assert session.execute(request).status == document.Status.OK
request.operation = document.Operation.CLOSE_ALL
state = session.execute(request)
assert state.effect.kind == document.EffectKind.DECIDE_CLOSE
request.operation, request.token = document.Operation.DECIDE, state.effect.token
request.decision = document.Decision.SAVE
state = session.execute(request)
request.operation, request.token = document.Operation.COMPLETE, state.effect.token
request.outcome = document.Outcome.FAILURE
state = session.execute(request)
assert state.status == document.Status.FAILED and state.documents[0].dirty
