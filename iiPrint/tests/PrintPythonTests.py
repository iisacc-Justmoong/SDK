import os
import sys
sys.path.insert(0, sys.argv[1])
import iiPrint as printing

if sys.platform == "win32" and os.environ.get("IISDK_EXPECT_SHARED") == "1":
    import ctypes
    from pathlib import Path
    native = Path(printing.__file__).with_name("iiPrint.dll")
    assert native.is_file()
    ctypes.WinDLL(str(native))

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
