#include <iiDocumentSession>
#include <cstdlib>
#include <iostream>
using namespace ii::document;
static void check(bool ok,const char* msg){if(!ok){std::cerr<<msg<<'\n';std::exit(1);}}
static Result open(Session& s,const char* id,const char* path,bool dirty){Request r; r.operation=Operation::open; r.document={id,path,dirty}; return s.execute(r);}
static Result call(Session& s,Operation op,const char* id=""){Request r; r.operation=op;r.id=id;return s.execute(r);}
static Result decide(Session& s,std::uint64_t token,Decision d){Request r;r.operation=Operation::decide;r.token=token;r.decision=d;return s.execute(r);}
static Result complete(Session& s,std::uint64_t token,Outcome o,const char* path=""){Request r;r.operation=Operation::complete;r.token=token;r.outcome=o;r.path=path;return s.execute(r);}
int main(){
    Session s(3);
    check(open(s,"a","/a",false).status==Status::ok,"open a");
    check(open(s,"b","/b",true).status==Status::ok,"open b");
    check(open(s,"c","/c",true).status==Status::ok,"open c");
    check(open(s,"c","/duplicate",false).status==Status::duplicate,"duplicate ID");
    auto x=call(s,Operation::snapshot); check(x.active=="c" && x.recent==std::vector<std::string>({"/c","/b","/a"}),"active and recent order");
    x=call(s,Operation::close_others); check(x.status==Status::pending && x.closed==std::vector<std::string>({"a"}) && x.effect.document_id=="b" && x.effect.kind==EffectKind::decide_close,"close others clean then prompt");
    auto stale=x.effect.token; x=decide(s,stale,Decision::save);
    check(x.effect.kind==EffectKind::save && x.effect.document_id=="b","save requested");
    check(complete(s,stale,Outcome::success).status==Status::stale,"old token rejected");
    auto save_token=x.effect.token;
    auto invalid_outcome=complete(s,save_token,static_cast<Outcome>(999));
    check(invalid_outcome.status==Status::invalid && invalid_outcome.effect.token==save_token && invalid_outcome.documents.size()==2,"unknown save outcome cannot close or abandon the pending effect");
    x=complete(s,save_token,Outcome::failure); check(x.status==Status::failed && x.documents.size()==2 && x.active=="c","failed save does not close b");
    x=call(s,Operation::close_others);
    check(open(s,"blocked","/blocked",false).status==Status::busy,"concurrent session changes are rejected");
    x=decide(s,x.effect.token,Decision::cancel);
    check(x.status==Status::cancelled && x.documents.size()==2,"cancel is not close success");
    x=call(s,Operation::close_others); x=decide(s,x.effect.token,Decision::save); x=complete(s,x.effect.token,Outcome::success);
    check(x.status==Status::completed && x.closed==std::vector<std::string>({"b"}) && x.documents.size()==1 && x.active=="c","successful close others");
    Request copy; copy.operation=Operation::save_copy; copy.id="c"; copy.path="/copy";
    x=s.execute(copy); check(x.effect.kind==EffectKind::save_copy && x.effect.path=="/copy","copy requests destination");
    x=complete(s,x.effect.token,Outcome::success);
    check(x.status==Status::completed && x.documents[0].path=="/c" && x.documents[0].dirty && x.recent[0]=="/b","copy leaves source and recent unchanged");
    x=s.execute(copy); x=complete(s,x.effect.token,Outcome::cancelled);
    check(x.status==Status::cancelled && x.documents[0].dirty && x.documents[0].path=="/c","copy cancellation preserves source");
    x=s.execute(copy); x=complete(s,x.effect.token,Outcome::failure);
    check(x.status==Status::failed && x.documents[0].dirty,"copy failure preserves source");
    copy.path="/c"; check(s.execute(copy).status==Status::invalid,"copy cannot overwrite source");
    x=call(s,Operation::revert,"c"); check(x.effect.kind==EffectKind::decide_revert,"revert prompts for dirty document");
    x=decide(s,x.effect.token,Decision::cancel); check(x.status==Status::cancelled && x.documents[0].dirty,"revert cancellation");
    x=call(s,Operation::revert,"c"); auto prompt=x.effect.token;
    Request intervening; intervening.operation=Operation::mark_dirty; intervening.id="c"; intervening.document.dirty=true;
    check(s.execute(intervening).status==Status::ok,"edit while confirmation is pending");
    x=decide(s,prompt,Decision::discard); check(x.status==Status::changed && x.documents[0].dirty,"stale discard decision must not discard unseen edits");
    x=call(s,Operation::revert,"c"); x=decide(s,x.effect.token,Decision::discard);
    check(x.effect.kind==EffectKind::revert && x.effect.revision==x.documents[0].revision,"revert exposes expected revision for atomic compare and replace");
    x=complete(s,x.effect.token,Outcome::failure); check(x.status==Status::failed && x.documents[0].dirty,"failed revert stays dirty");
    x=call(s,Operation::revert,"c"); x=decide(s,x.effect.token,Decision::discard); x=complete(s,x.effect.token,Outcome::success);
    check(x.status==Status::completed && !x.documents[0].dirty,"successful revert marks clean");
    open(s,"d","",true); x=call(s,Operation::close_all); check(x.closed==std::vector<std::string>({"c"}) && x.effect.document_id=="d","close all prompt after clean");
    x=decide(s,x.effect.token,Decision::save); auto token=x.effect.token;
    Request edit; edit.operation=Operation::mark_dirty; edit.id="d"; edit.document.dirty=true; check(s.execute(edit).status==Status::ok,"editing during pending save is reported");
    x=complete(s,token,Outcome::success,"/d"); check(x.status==Status::changed && x.documents.size()==1 && x.documents[0].dirty,"concurrent edit prevents close");
    x=call(s,Operation::close_all); x=decide(s,x.effect.token,Decision::save); x=complete(s,x.effect.token,Outcome::success,"/d");
    check(x.status==Status::completed && x.closed==std::vector<std::string>({"d"}) && x.documents.empty() && x.active.empty(),"untitled save success closes all");
    Session restored(2);
    Request recent; recent.operation=Operation::restore_recent; recent.recent={"/one","/two","/one","","/three"};
    x=restored.execute(recent); check(x.recent==std::vector<std::string>({"/one","/two"}),"restored recent list is bounded and deduplicated");
    open(restored,"untitled","",true);
    check(call(restored,Operation::revert,"untitled").status==Status::invalid,"untitled document has no persisted version to revert");
    x=call(restored,Operation::close_all); x=decide(restored,x.effect.token,Decision::save);
    token=x.effect.token; x=complete(restored,token,Outcome::success);
    check(x.status==Status::invalid && x.documents.size()==1 && x.effect.token==token,"untitled save needs a destination before closing");
    x=complete(restored,token,Outcome::cancelled);
    check(x.status==Status::cancelled && x.documents.size()==1,"cancelled save does not close");
    x=call(restored,Operation::close_all);
    token=x.effect.token; x=decide(restored,token,static_cast<Decision>(999));
    check(x.status==Status::invalid && x.effect.token==token && x.documents.size()==1,"unknown decision cannot initiate save or discard");
    x=decide(restored,token,Decision::discard);
    check(x.status==Status::completed && x.closed==std::vector<std::string>({"untitled"}),"explicit discard closes dirty document");
    check(complete(restored,token,Outcome::success,"/late").status==Status::stale,"old success cannot close a later session state");
    Session saves(3);
    check(open(saves,"first","",true).status==Status::ok,"open untitled for ordinary save");
    Request saved; saved.operation=Operation::mark_saved; saved.id="first";
    check(saves.execute(saved).status==Status::invalid,"ordinary save requires an explicit saved path");
    saved.path="/first"; saved.document.revision=0;
    x=saves.execute(saved);
    check(x.status==Status::completed && x.documents.size()==1 && x.active=="first" &&
          x.documents[0].path=="/first" && !x.documents[0].dirty && x.recent==std::vector<std::string>({"/first"}),
          "ordinary save must retain the document and update its path and recent list");
    Request changed; changed.operation=Operation::mark_dirty; changed.id="first"; changed.document.dirty=true;
    check(saves.execute(changed).documents[0].revision==1,"an edit advances the saved document revision");
    saved.path="/stale"; x=saves.execute(saved);
    check(x.status==Status::changed && x.documents[0].dirty && x.documents[0].path=="/first" &&
          x.recent==std::vector<std::string>({"/first"}), "stale save must not clear an edit or change its source");
    saved.document.revision=1; saved.path="/renamed"; x=saves.execute(saved);
    check(x.status==Status::completed && !x.documents[0].dirty && x.documents[0].path=="/renamed" &&
          x.recent==std::vector<std::string>({"/renamed","/first"}), "Save As records the new source and recent order");
    check(open(saves,"other","/taken",false).status==Status::ok,"open a separate document");
    saved.path="/taken"; x=saves.execute(saved);
    check(x.status==Status::duplicate && x.documents[0].path=="/renamed" && x.recent.front()=="/taken",
          "Save As must not alias another open document");
    saved.id="missing"; check(saves.execute(saved).status==Status::not_found,"ordinary save requires an existing identity");
    saved.id="first"; saved.path="/again";
    check(saves.execute(changed).status==Status::ok,"prepare a pending close decision");
    x=call(saves,Operation::close,"first"); check(x.status==Status::pending,"dirty close waits for a decision");
    saved.document.revision=2; check(saves.execute(saved).status==Status::busy,"ordinary save cannot bypass a pending close");
    check(decide(saves,x.effect.token,Decision::cancel).status==Status::cancelled,"cancel preserves the pending document");
}
