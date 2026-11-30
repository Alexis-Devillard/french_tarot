#include "local_terminal.h"

void doPlayerBids(Controler& controler, std::ostream& out, std::istream& in)
{
    out << "====== Bids Phase ======" << "\n";

    const size_t dealerIndex = controler.getDealerIndex();
    const size_t playerNumber = controler.getPlayerNumber();

    out << "Dealer is player " << controler.getDealer().getName() << "\n";

    for (size_t i = 0; i < playerNumber; i++)
    {
        Player& player = controler.getPlayer((dealerIndex + 1 + i) % playerNumber);
        std::string input;
        Bids selectedBid = Bids::None;

        out << "Bids are None(0), Small(1), Guard(2), Guard with dog(3) and Guard without dog(4)\n";
        out << "Bid of player " << player.getName() << " : ";

        while (true)
        {
            in >> input;

            int choice;
            std::size_t charsRead = 0;

            try
            {
                choice = std::stoi(input, &charsRead);
            }
            catch (const std::invalid_argument&)
            {
                out << "Invalide choice. Enter a number between 0 and 4.\n";
                continue;
            }
            catch (const std::out_of_range&)
            {
                out << "Invalide choice. Enter a number between 0 and 4.\n";
                continue;
            }

            switch (choice)
            {
                case 0: selectedBid = Bids::None; break;
                case 1: selectedBid = Bids::Small; break;
                case 2: selectedBid = Bids::Guard; break;
                case 3: selectedBid = Bids::Guard_without_dog; break;
                case 4: selectedBid = Bids::Guard_against_dog; break;
                default:
                    out << "Invalide choice. Enter a number between 0 and 4.\n";
                    continue;
            }
            break;
        }
        player.setBid(selectedBid);
    }
}