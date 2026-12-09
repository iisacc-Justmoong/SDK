#include <iiCommandRegistry>
int main() { ii::command::Registry instance; return instance.execute({}).status == ii::command::Status::ok ? 0 : 1; }
