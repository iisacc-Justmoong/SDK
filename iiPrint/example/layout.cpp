#include <iiPrint>
// The application passes the resulting ticket and pages to its platform adapter.
int main() {
    ii::print::Ticket ticket;
    ticket.paper = {210, 297}; ticket.pages = {{100, 150}};
    return ii::print::layout(ticket).error == ii::print::Error::none ? 0 : 1;
}
