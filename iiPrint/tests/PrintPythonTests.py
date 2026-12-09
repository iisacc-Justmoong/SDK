import sys
sys.path.insert(0, sys.argv[1])
import iiPrint as printing

paper = printing.Size()
paper.width, paper.height = 210, 297
page = printing.Size()
page.width, page.height = 100, 100
ticket = printing.Ticket()
ticket.paper, ticket.pages, ticket.copies = paper, [page, page], 2
result = printing.layout(ticket)
assert result.error == printing.Error.none and len(result.sheets) == 4
assert result.sheets[2].copy == 1 and result.sheets[2].placements[0].page == 0
assert result.sheets[0].placements[0].clip_width == 210
state = printing.State()
state = printing.transition(state, printing.Event.begin).state
state = printing.transition(state, printing.Event.accepted, "printer-job").state
state = printing.transition(state, printing.Event.cancel).state
state = printing.transition(state, printing.Event.completed).state
assert state.phase == printing.Phase.completed
