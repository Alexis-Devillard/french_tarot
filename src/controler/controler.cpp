#include "controler.h"

#include <random>
#include <spdlog/spdlog.h>
#include <stdexcept>

/**
 * @brief Constructs a controller without any players.
 */
Controler::Controler()
{
    spdlog::info("Controller created without players");
}

/**
 * @brief Constructs a controller for a game with the specified number of players.
 *
 * Creates the players and initializes the deck.
 * @throws std::invalid_argument if the number of players is not between 3 and 5.
 */
Controler::Controler(int nbPlayers)
{
    spdlog::info("Creating controller for {} players", nbPlayers);

    // Player init
    if (nbPlayers < 3 || nbPlayers > 5)
    {
        spdlog::error("Cannot create controller: invalid player count {}", nbPlayers);
        throw std::invalid_argument("Number of players must be between 3 and 5.");
    }

    players.reserve(nbPlayers);

    for (int i = 0; i < nbPlayers; ++i)
    {
        players.emplace_back(Player(std::to_string(i + 1)));
    }
}

/**
 * @brief Resets player scores and prepares all clases for a new game.
 *
 * Sets the dealer, then initializes the draw pile.
 *
 * @throws std::logic_error if the number of players is not between 3 and 5.
 */
void Controler::initNewGame()
{
    if (players.size() < 3 || players.size() > 5)
    {
        spdlog::error("Cannot initialize game: invalid player count {}", players.size());
        throw std::logic_error("Number of players must be between 3 and 5.");
    }

    spdlog::info("Initializing a new game with {} players", players.size());

    // Initial distribution setup
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<std::size_t> dist(0, players.size() - 1);
    this->dealerIndex = dist(gen);
    spdlog::debug("Selected player {} as dealer", this->players[dealerIndex].getName());

    // Player setup
    for (Player& player: this->players) {
        player.reset();
    }

    // Drawpile setup
    this->deck.initDrawPile();
    spdlog::debug("Initialized draw pile");
}

/**
 * @brief Deals cards to each player and places the remaining cards in the dog.
 *
 * Cards are dealt in packets of three, starting with the player after the dealer.
 * @throws std::logic_error if there are no players, too few cards for the dog,
 * or the remaining cards cannot be distributed evenly in packets of three.
 */
void Controler::distributeCards()
{
    const std::size_t playerCount = players.size();
    if (playerCount == 0)
    {
        spdlog::error("Cannot distribute cards without players");
        throw std::logic_error("Cannot distribute cards without players.");
    }

    const std::size_t drawPileSize = deck.getDrawPileSize();
    const std::size_t dogSize = (playerCount == 5) ? 3 : 6;
    spdlog::info("Distributing {} cards among {} players; dog size is {}",
                 drawPileSize, playerCount, dogSize);

    if (drawPileSize < dogSize)
    {
        spdlog::error("Cannot distribute cards: draw pile has {} cards, but dog requires {}",
                      drawPileSize, dogSize);
        throw std::logic_error("Not enough cards in the draw pile.");
    }

    const std::size_t cardsPerPlayer = (drawPileSize - dogSize) / playerCount;

    if ((drawPileSize - dogSize) % playerCount != 0 || cardsPerPlayer % 3 != 0)
    {
        spdlog::error("Cannot distribute {} cards evenly among {} players",
                      drawPileSize - dogSize, playerCount);
        throw std::logic_error("The draw pile cannot be distributed evenly.");
    }

    const std::size_t firstPlayer = (this->dealerIndex + 1) % playerCount;
    spdlog::debug("Each player will receive {} cards, starting with player {}",
                  cardsPerPlayer, firstPlayer + 1);

    // Deal the cards
    for (std::size_t packet = 0; packet < cardsPerPlayer / 3; ++packet)
    {
        for (std::size_t offset = 0; offset < playerCount; ++offset)
        {
            // Draw 3 cards from the deck and add them to this player’s hand.
            for (size_t i = 0; i < 3; i++)
            {
                this->players[(firstPlayer + offset) % playerCount].addCardToHand(this->deck.drawCard());
            }   
        }

        // Add cards to the dog if not already full
        if (packet * 3 < dogSize)
        {
            for (size_t i = 0; i < 3; i++)
            {
                this->board.addCardToDog(this->deck.drawCard());
            }
        }
    }

    // Verify that no player is dealt only the 1 of trumps and no others (counting the excuse as a trump) 
    // If yes: the hand is cancelled and the cards are thrown in and the next dealer deals.
    for (Player& player: this->players) {
        if (player.getNumberOfTrumps() == 1)
        {
            if (player.hasOneOfTrump())
            {
                spdlog::info("Redealing because a player has only the 1 of trumps");
                this->initNewRound();
                this->distributeCards();
            }
        }
    }

    spdlog::info("Card distribution complete");
}

/**
 * @brief Compare the bid of every player. Select the taker or end the hand.
 *
 * A taker is selected only if one bid is not a pass.
 * Return true if a taker is selected and false otherwise
 */
bool Controler::compareBids()
{
    spdlog::info("Comparing bids from {} players", this->players.size());
    Bids max = Bids::None;
    size_t newTakerIndex = 0;
    for(size_t i = 0; i < this->players.size(); i++) 
    {
        Player& player = this->players[i];
        if(player.getBid() > max)
        {
            max = player.getBid();
            newTakerIndex = i;
        }
    }

    // If no bid, we giveup the round and init a new one
    if (max == Bids::None)
    {
        spdlog::info("No player bid; starting a new round");
        this->initNewRound();
        return false;
    }

    this->takerIndex = newTakerIndex;
    spdlog::info("Player {} selected as taker", this->players[takerIndex].getName());
    spdlog::info("Comparing bids complete");
    return true;
}

/**
 * @brief Depending on the bid, give the dog or not to the right team
 * 
 * return true if there is a need to discards cards for the taker, false otherwise
 */
bool Controler::distributeDog(Bids bid)
{
    spdlog::info("Distributing dog for bid '{}'", to_string(bid));

    if (bid == Bids::None)
    {
        spdlog::error("Cannot distribute dog for a None bid");
        throw std::invalid_argument("Can't distribute dog if the bid is None");
    }
    
    /**
     * Case of small and guard
     * - the cards in the dog are known to everyone
     * - the taker add the dog to his hand and discard the same number of cards taken in the dog to his won cards
     * - the discarded cards must not include trumps, kings or the excuse if possible
     */
    if (bid == Bids::Small || bid == Bids::Guard)
    {
        this->board.setDogVisibility(true);
        this->board.setisDogForTaker(true);
        for (size_t i = 0; i < this->board.getDogSize(); i++)
        {
            this->getTaker().addCardToHand(this->board.getDogCard(i));   
        }
        this->board.setisDogAlreadyTaken(true);
        spdlog::debug("Dog added to taker's hand; discarding is required");
        return true;
    }
    /**
     * Case of guard without dog
     * - nobody know the cards in the dog
     * - the taker add the dog to his won cards
     */
    else if (bid == Bids::Guard_without_dog)
    {
        this->board.setDogVisibility(false);
        this->board.setisDogForTaker(true);
        this->board.setisDogAlreadyTaken(false);
        spdlog::debug("Dog assigned to taker's team without being revealed");
        return false;
    }
    /**
     * Case of Guatd against dog
     * - nobody know the cards in the dog
     * - the team against the taker add the dog to their won cards
     */
    else if (bid == Bids::Guard_against_dog)
    {
        this->board.setDogVisibility(false);
        this->board.setisDogForTaker(false);
        this->board.setisDogAlreadyTaken(false);
        spdlog::debug("Dog assigned to the opposing team without being revealed");
        return false;
    }
    else
    {
        spdlog::error("Cannot distribute dog for unknown bid {}", to_string(bid));
        throw std::invalid_argument("Unknow bid");
    }
}

/**
 * @brief End the hand in progress and pass it to the next dealer
 * 
 * Clear the hand of every player, init the draw pile and assign the new dealer.
 */
void Controler::initNewRound()
{
    spdlog::info("Starting a new round");

    // Players
    for (Player& player: this->players) {
        player.emptyHand();
    }
    // Deck
    this->deck.initDrawPile();
    // Board
    this->board.emptyDog();
    // Controler
    this->dealerIndex = (this->dealerIndex + 1) % this->players.size();
    spdlog::debug("Dealer advanced to player {}", this->players[dealerIndex].getName());
}

std::size_t Controler::getDealerIndex() const
{
    return this->dealerIndex;
}

std::size_t Controler::getTakerIndex() const
{
    return this->takerIndex;
}

Player& Controler::getTaker()
{
    return this->getPlayer(this->getTakerIndex());
}

Player& Controler::getDealer()
{
    return this->getPlayer(this->getDealerIndex());
}

Player& Controler::getPlayer(std::size_t index)
{
    if (index >= this->players.size())
    {
        spdlog::error("Player index {} is out of range for {} players",
                      index, this->players.size());
        throw std::invalid_argument("Index must be in the range [0; number of player - 1]");
    }

    return this->players[index];
}

const Player& Controler::getPlayer(std::size_t index) const
{
    if (index >= this->players.size())
    {
        spdlog::error("Player index {} is out of range for {} players",
                      index, this->players.size());
        throw std::invalid_argument("Index must be in the range [0; number of player - 1]");
    }

    return this->players[index];
}

size_t Controler::getPlayerNumber() const
{
    return this->players.size();
}

size_t Controler::getDogSize() const
{
    return this->board.getDogSize();
}

/**
 * @brief Returns a text representation of the controller.
 */
string Controler::display() const
{
    string result;
    result += "====== Players ======\n";
    for (const Player& player : this->players)
    {
        result += player.display() + "\n";
    }

    result += "====== Board ======\n";
    result += this->board.display() + "\n";

    result += "====== Deck ======\n";
    result += this->deck.display() + "\n";

    result += "====== Controler ======\n";
    result += "Dealer: " + this->getPlayer(this->getDealerIndex()).getName() + "\n";
    result += "Taker: " + this->getPlayer(this->getTakerIndex()).getName() + "\n";
    
    return result;
}

/**
 * @brief Writes the controller's text representation to a stream.
 */
std::ostream &operator<<(std::ostream &os, const Controler &controler)
{
    return os << controler.display();
}
