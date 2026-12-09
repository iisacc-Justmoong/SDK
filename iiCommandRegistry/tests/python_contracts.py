import ii_command_registry as cr

r = cr.Registry()
c = cr.Command()
c.id, c.title = 'view.rulers', 'Rulers'
rte = cr.Route()
rte.target = 'window'
c.routes = [rte]
k = cr.Shortcut()
k.key, k.control = 'r', True
c.shortcuts = [k]
q = cr.Request()
q.operation, q.command = cr.Operation.ADD, c
assert r.execute(q).status == cr.Status.OK
q.operation, q.shortcut = cr.Operation.RESOLVE_SHORTCUT, k
match = r.execute(q)
assert match.status == cr.Status.OK and match.matches[0].command_id == c.id
q.operation, q.query = cr.Operation.SEARCH, 'RUL'
assert r.execute(q).commands[0].id == c.id
# Update retains identity while the host switches the focused instance.
dynamic = cr.Route()
dynamic.scope = 'canvas'
c.routes = [dynamic, rte]
q.operation, q.command = cr.Operation.UPDATE, c
assert r.execute(q).status == cr.Status.OK
ctx = cr.Context()
ctx.focus, ctx.focus_targets = ['canvas'], {'canvas': 'first-editor'}
q.operation, q.id, q.context = cr.Operation.RESOLVE, c.id, ctx
assert r.execute(q).matches[0].target == 'first-editor'
ctx.focus_targets = {'canvas': 'second-editor'}
q.context = ctx
assert r.execute(q).matches[0].target == 'second-editor'
other = cr.Command()
other.id, other.title, other.routes, other.shortcuts = 'view.other', 'Other', [rte], [k]
q.operation, q.command = cr.Operation.ADD, other
assert r.execute(q).status == cr.Status.OK
q.operation, q.shortcut = cr.Operation.RESOLVE_SHORTCUT, k
assert r.execute(q).status == cr.Status.CONFLICT
