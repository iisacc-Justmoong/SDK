import sys
sys.path.insert(0, sys.argv[1])
import iiAutomation as automation

spec = automation.CommandSpec()
spec.id, spec.version = "save", "v1"
step = automation.Step()
step.command_id, step.command_version = "save", "v1"
plan = automation.prepare([spec], [step], automation.FailurePolicy.stop)
assert plan.error == automation.Error.none
state = automation.start(plan.plan).state
event = automation.Event()
event.kind = automation.EventKind.proceed
dispatched = automation.advance(state, event)
assert dispatched.action == automation.Action.dispatch and dispatched.dispatch.command_id == "save"
event.kind, event.index = automation.EventKind.succeeded, 0
finished = automation.advance(dispatched.state, event)
assert finished.state.phase == automation.Phase.completed
assert finished.state.items[0].status == automation.ItemStatus.succeeded

argument = automation.Argument()
for value in (42, True, 3.5, "hello"):
    argument.value = value
    assert type(argument.value) is type(value) and argument.value == value
