#include "controler/controler.h"
#include "terminal_interface/local_terminal.h"
#include "logger/logger.h"

#include <iostream>
#include <spdlog/spdlog.h>


int main() {
    // TODO ajouter des logs avec trois niveaux: info, debbug et error
    
    // Setup logger to be for a file or for a terminal
    initLogger(true, "../logs/tarot.log");

    Controler controler = Controler(3);
    controler.initNewGame();

    bool takerSelected = false;
    do 
    {
        controler.distributeCards();
        doPlayerBids(controler, std::cout, std::cin);
        takerSelected = controler.compareBids();
        if (!takerSelected)
        {
            std::cout << "No one take this round, starting a new round !" << "\n";
        }
    } while (!takerSelected);

    bool shouldDiscard = controler.distributeDog(controler.getTaker().getBid());
    if (shouldDiscard)
    {
        // Discards cards for the takker if needed
        takerDiscardChoice(controler, std::cout, std::cin);
    }

    std::cout << controler;

    // Begin round

    return 0;
}