"""A host resolves a shortcut to a command and opaque target."""
import ii_command_registry as registry

commands = registry.Registry()
command = registry.Command()
command.id, command.title = "view.rulers", "Rulers"
route = registry.Route()
route.target = "main-editor"
shortcut = registry.Shortcut()
shortcut.key, shortcut.meta = "r", True
command.routes, command.shortcuts = [route], [shortcut]
request = registry.Request()
request.operation, request.command = registry.Operation.ADD, command
assert commands.execute(request).status == registry.Status.OK
request.operation, request.shortcut = registry.Operation.RESOLVE_SHORTCUT, shortcut
result = commands.execute(request)
assert result.status == registry.Status.OK
assert (result.matches[0].command_id, result.matches[0].target) == (command.id, route.target)
