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
