#include "local_terminal.h"

#include <cstdlib>

namespace
{
    /**
     * @brief Converts a terminal input string to an integer.
     *
     * @return true if the conversion succeeds, false otherwise.
     */
    bool verifyInput(int& result, std::string input)
    {
        std::size_t charsRead = 0;
        try
        {
            result = std::stoi(input, &charsRead);
            return true;
        }
        catch (const std::invalid_argument&)
        {
            return false;
        }
        catch (const std::out_of_range&)
        {
            return false;
        }
    }

    /**
     * @brief Clears the terminal screen.
     */
    void clearTerminalScreen()
    {
        #ifdef _WIN32
            system("cls");
        #else
            system("clear");
        #endif
    }
}

/**
 * @brief Prompts players for bids during the bidding phase.
 */
void doPlayerBids(Controler& controler, std::ostream& out, std::istream& in)
{
    const size_t dealerIndex = controler.getDealerIndex();
    const size_t playerNumber = controler.getPlayerNumber();

    for (size_t i = 0; i < playerNumber; i++)
    {
        // Info display
        out << "====== Bids Phase ======" << "\n";

        Player& player = controler.getPlayer((dealerIndex + 1 + i) % playerNumber);
        std::string input;
        Bids selectedBid = Bids::None;

        out << "Bids are None(0), Small(1), Guard(2), Guard with dog(3) and Guard without dog(4)\n";
        out << "Bid of player " << player.getName() << " : ";

        while (true)
        {
            in >> input;

            int choice;

            if (!verifyInput(choice, input))
            {
                out << "Invalid choice. Enter a number between 0 and 4.\n";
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
                    out << "Invalid choice. Enter a number between 0 and 4.\n";
                    continue;
            }
            break;
        }

        player.setBid(selectedBid);
        clearTerminalScreen();
    }
}

/**
 * @brief Lets the taker discard cards from the hand.
 */
void takerDiscardChoice(Controler& controler, std::ostream& out, std::istream& in)
{
    Player& taker = controler.getTaker();
    
    // Verify if we have enought cards to avoid discarding trumps
    bool canDiscardTrumps = (taker.getHandSize() - taker.getNumberOfTrumps()) < controler.getDogSize();
    int remainingDiscard = controler.getDogSize();

    while (remainingDiscard > 0)
    {
        out << "====== Discard Phase ======\n";
        out << "Player " << taker.getName() << " must discard\n";

        int choice;
        for (size_t i = 0; i < taker.getHandSize(); i++)
        {
            if (!canDiscardTrumps && taker.getCard(i)->isTrump())
            {
                continue;
            }
            
            if (i < 10) {
                out << "[" << std::to_string(i) << "]   ";
            } 
            else {
                out << "[" << std::to_string(i) << "]  ";
            }
            out << *taker.getCard(i) << "\n";
        }

        out << "Select the number of a card to discard (still ";
        out << std::to_string(remainingDiscard) << " card(s) to discard): ";
        std::string input;
        in >> input;

        while (
            !verifyInput(choice, input) || 
            (choice < 0 || choice >= taker.getHandSize()) ||
            (!canDiscardTrumps && taker.getCard(choice)->isTrump())            
        )
        {
            out << "Invalid choice. Enter a number in the list above: ";
            in >> input;
        }

        taker.discardCard(choice);
        remainingDiscard -= 1;
        clearTerminalScreen();
    }    
}
