#include <iiDocumentSession>
// The host retains the session so it can respond to the returned prompt. The
// example does not own a document or write a file.
ii::document::Result example_close_request(ii::document::Session& session) {
    using namespace ii::document;
    Request open;
    open.operation = Operation::open;
    open.document = {.id="document-1", .path="/artwork", .dirty=true};
    auto opened = session.execute(open);
    if (opened.status != Status::ok) return opened;
    Request close;
    close.operation = Operation::close_all;
    return session.execute(close);
}
