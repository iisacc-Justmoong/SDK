#include <iiDocumentSession>

int main()
{
    using namespace ii::document;
    Session session;
    Request request;
    request.operation = Operation::open;
    request.document = {.id = "canvas", .dirty = true};
    if (session.execute(request).status != Status::ok) return 1;
    request.operation = Operation::mark_saved;
    request.id = "canvas";
    request.path = "/saved.iisc";
    request.document.revision = 0;
    const auto saved = session.execute(request);
    if (saved.status != Status::completed || saved.documents.size() != 1 ||
        saved.documents.front().dirty || saved.documents.front().path != request.path) return 2;
    request.operation = Operation::mark_dirty;
    request.document.dirty = true;
    if (session.execute(request).status != Status::ok) return 3;
    request.operation = Operation::mark_saved;
    const auto stale = session.execute(request);
    return stale.status == Status::changed && stale.documents.front().dirty ? 0 : 4;
}
