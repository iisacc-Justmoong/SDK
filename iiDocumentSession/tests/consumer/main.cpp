#include <iiDocumentSession>
int main() { ii::document::Session instance; return instance.execute({}).status == ii::document::Status::ok ? 0 : 1; }
