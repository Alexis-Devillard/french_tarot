#include "controler/controler.h"
#include "terminal_interface/local_terminal.h"

#include <iostream>


int main() {
    
    Controler controler = Controler(3);

    controler.initNewGame();

    bool takkerSelected = false;
    do 
    {
        controler.distributeCards();
        doPlayerBids(controler, std::cout, std::cin);
        takkerSelected = controler.compareBids();
        std::cout << "No taker for this round !\n";
    } while (!takkerSelected);

    std::cout << controler;

    bool shouldDiscard = controler.distributeDog(controler.getTaker().getBid());
    if (shouldDiscard)
    {
        // Discards cards for the takker if needed
    }

    // Begin round

    return 0;
}