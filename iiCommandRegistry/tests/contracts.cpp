#include <iiCommandRegistry>
#include <cstdlib>
#include <iostream>
using namespace ii::command;
static void check(bool ok, const char* message) { if (!ok) { std::cerr << message << '\n'; std::exit(1); } }
static Command ruler() {
    return {.id="view.rulers", .title="Rulers", .keywords={"measure"},
            .conditions={{"document", true}},
            .routes={{"text", "text.rulers", {{"text_support", true}}}, {"canvas", "canvas.rulers", {}}, {"", "window.rulers", {}}},
            .shortcuts={{"r", true}}, .placements={{"menu", "View", 20}, {"toolbar", "Main", 10}}};
}
int main() {
    Registry registry;
    Request request; request.operation=Operation::add; request.command=ruler();
    check(registry.execute(request).status==Status::ok,"ruler registration");
    check(registry.execute(request).status==Status::duplicate,"duplicate ID must fail");
    request.command.id=""; check(registry.execute(request).status==Status::invalid,"empty ID must fail");
    request.command=ruler(); request.command.id="bad"; request.command.routes.push_back({"canvas","other",{}});
    check(registry.execute(request).status==Status::invalid,"duplicate route must fail");
    request.operation=Operation::resolve; request.id="view.rulers";
    check(registry.execute(request).status==Status::disabled,"missing condition must fail closed");
    request.context.facts={{"document",true},{"text_support",true}};
    request.context.focus={"text","canvas"};
    auto result=registry.execute(request);
    check(result.status==Status::ok && result.matches.size()==1 && result.matches[0].target=="text.rulers","nearest focus route");
    request.context.facts["text_support"]=false;
    result=registry.execute(request); check(result.matches.size()==1 && result.matches[0].target=="canvas.rulers","eligible ancestor route");
    request.context.focus={"unknown"}; result=registry.execute(request);
    check(result.matches.size()==1 && result.matches[0].target=="window.rulers","global fallback");
    request.operation=Operation::resolve_shortcut; request.shortcut={"R",true};
    result=registry.execute(request); check(result.status==Status::ok && result.matches[0].command_id=="view.rulers","shortcut equals menu command ID");
    request.operation=Operation::add; request.command=ruler(); request.command.id="view.guides"; request.command.title="Guides";
    request.command.conditions={{"guides",true}}; request.command.placements={{"menu","View",5}};
    check(registry.execute(request).status==Status::ok,"second command");
    request.operation=Operation::conflicts; result=registry.execute(request);
    check(result.conflicts.size()==1 && result.conflicts[0].command_ids.size()==2,"potential conflicts reported");
    request.operation=Operation::resolve_shortcut; request.shortcut={"r",true}; request.context.facts["guides"]=true;
    result=registry.execute(request); check(result.status==Status::conflict && result.matches.size()==2,"active conflict must not select a command");
    request.context.facts["guides"]=false; result=registry.execute(request);
    check(result.status==Status::ok && result.matches.size()==1 && result.matches[0].command_id=="view.rulers","disabled conflicting command excluded");
    request.operation=Operation::search; request.query="MEAS"; result=registry.execute(request);
    check(result.commands.size()==2,"searches command keywords case-insensitively");
    request.query="some document text"; check(registry.execute(request).commands.empty(),"search excludes document text");
    request.operation=Operation::placements; request.surface="menu"; result=registry.execute(request);
    check(result.placements.size()==2 && result.placements[0].command_id=="view.guides" && result.placements[1].command_id=="view.rulers","placement order");
    request.operation=Operation::remove; request.id="view.guides"; check(registry.execute(request).status==Status::ok,"remove");
    request.operation=Operation::conflicts; check(registry.execute(request).conflicts.empty(),"removed conflicts disappear");
    request.operation=Operation::resolve; request.id="unknown"; check(registry.execute(request).status==Status::not_found,"unknown ID");
    Request change; change.operation=Operation::update; change.command=ruler();
    change.command.routes={{"canvas", "", {}}, {"", "window.rulers", {}}};
    check(registry.execute(change).status==Status::ok,"update existing descriptor atomically");
    Request focus; focus.operation=Operation::resolve; focus.id="view.rulers";
    focus.context.focus={"canvas"}; focus.context.facts={{"document",true}}; focus.context.focus_targets={{"canvas","document-17"}};
    result=registry.execute(focus); check(result.status==Status::ok && result.matches[0].target=="document-17","focused instance is supplied at execution time");
    focus.context.focus_targets["canvas"]="document-18";
    check(registry.execute(focus).matches[0].target=="document-18","focus target changes without changing stable command ID");
    change.command.id="missing"; check(registry.execute(change).status==Status::not_found,"update cannot register another ID");
    change.command.id="view.rulers"; change.command.routes={{"", "", {}}};
    check(registry.execute(change).status==Status::invalid,"invalid replacement is rejected");
    check(registry.execute(focus).matches[0].target=="document-18","invalid replacement retains the last valid definition");
    Request invalid; invalid.operation=static_cast<Operation>(999);
    check(registry.execute(invalid).status==Status::invalid,"unknown operation must never appear successful");
}
