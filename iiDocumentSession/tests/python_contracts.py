import ii_document_session as ds

s = ds.Session(5)
d = ds.Document()
d.id, d.path, d.dirty = 'document', '/original', True
q = ds.Request()
q.operation, q.document = ds.Operation.OPEN, d
assert s.execute(q).status == ds.Status.OK
q.operation, q.id, q.path = ds.Operation.SAVE_COPY, d.id, '/copy'
result = s.execute(q)
assert result.effect.kind == ds.EffectKind.SAVE_COPY
q.operation, q.token, q.outcome = ds.Operation.COMPLETE, result.effect.token, ds.Outcome.SUCCESS
result = s.execute(q)
assert result.status == ds.Status.COMPLETED and result.documents[0].path == '/original' and result.documents[0].dirty
q.operation, q.id = ds.Operation.CLOSE_ALL, ''
result = s.execute(q)
q.operation, q.token, q.decision = ds.Operation.DECIDE, result.effect.token, ds.Decision.SAVE
result = s.execute(q)
q.operation, q.token, q.outcome = ds.Operation.COMPLETE, result.effect.token, ds.Outcome.FAILURE
result = s.execute(q)
assert result.status == ds.Status.FAILED and len(result.documents) == 1
q.operation, q.id = ds.Operation.REVERT, d.id
state = s.execute(q)
assert state.effect.kind == ds.EffectKind.DECIDE_REVERT
q.operation, q.token, q.decision = ds.Operation.DECIDE, state.effect.token, ds.Decision.DISCARD
state = s.execute(q)
assert state.effect.kind == ds.EffectKind.REVERT and state.effect.revision == state.documents[0].revision
revision_token = state.effect.token
q.operation, q.id = ds.Operation.MARK_DIRTY, d.id
q.document = d
assert s.execute(q).status == ds.Status.OK
q.operation, q.token, q.outcome = ds.Operation.COMPLETE, revision_token, ds.Outcome.SUCCESS
state = s.execute(q)
assert state.status == ds.Status.CHANGED and state.documents[0].dirty

ordinary = ds.Session(3)
document = ds.Document()
document.id, document.path, document.dirty = 'untitled', '', True
request = ds.Request()
request.operation, request.document = ds.Operation.OPEN, document
assert ordinary.execute(request).status == ds.Status.OK
request.operation, request.id, request.path = ds.Operation.MARK_SAVED, document.id, '/saved'
request.document.revision = 0
state = ordinary.execute(request)
assert state.status == ds.Status.COMPLETED and state.active == document.id and not state.documents[0].dirty
assert state.documents[0].path == '/saved' and state.recent == ['/saved']
request.operation, request.document.dirty = ds.Operation.MARK_DIRTY, True
assert ordinary.execute(request).documents[0].revision == 1
request.operation, request.path, request.document.revision = ds.Operation.MARK_SAVED, '/stale', 0
state = ordinary.execute(request)
assert state.status == ds.Status.CHANGED and state.documents[0].path == '/saved' and state.documents[0].dirty
