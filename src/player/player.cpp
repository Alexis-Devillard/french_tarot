#include "player.h"

#include <spdlog/spdlog.h>
#include <stdexcept>

/**
 * @brief Creates a player with the given name and an initial score of zero.
 */
Player::Player(string name)
{
    this->name = name;
    this->score = 0;
    this->bid = Bids::None;
    spdlog::info("Created player '{}'", this->name);
}

/**
 * @brief Resets the player's score, clears their hand and bid.
 */
void Player::reset()
{
    spdlog::info("Resetting player '{}'", this->name);
    this->score = 0;
    this->hand.clear();
    this->bid = Bids::None;
}

/**
 * @brief Adds a card to the player's hand.
 */
void Player::addCardToHand(Card *card)
{
    this->hand.push_back(card);
    spdlog::debug("Added a card to player '{}'; hand now contains {} cards",
                  this->name, this->hand.size());
}

/**
 * @brief Adds a card to the player's won cards.
 */
void Player::addCardToWonCards(Card *card)
{
    this->wonCards.push_back(card);
    spdlog::debug("Added a won card for '{}'; player now has {} won cards",
                  this->name, this->wonCards.size());
}

/**
 * @brief Removes all cards from the player's hand.
 */
void Player::emptyHand()
{
    spdlog::info("Removing {} cards from player '{}'", this->hand.size(), this->name);
    this->hand.clear();
}

/**
 * @brief Discards a card from the player's hand.
 *
 * Moves the selected card to the player's won cards.
 * @throws std::invalid_argument if the index is outside the hand.
 */
void Player::discardCard(size_t index)
{
    if (index >= this->getHandSize())
    {
        spdlog::error("Cannot discard card at index {}: player '{}' has {} cards",
                      index, this->name, this->hand.size());
        throw std::invalid_argument("Index can't be bigger than the hand size");
    }

    this->wonCards.push_back(this->hand[index]);
    this->hand.erase(this->hand.begin() + index);
    spdlog::debug("'{}' discarded the card {}", this->name, this->wonCards.back()->display());
}

string Player::getName() const
{
    return name;
}

void Player::setName(string &name)
{
    this->name = name;
}

int Player::getScore() const
{
    return this->score;
}

void Player::setScore(int score)
{
    this->score = score;
}

std::size_t Player::getHandSize() const
{
    return this->hand.size();
}

std::size_t Player::getNumberOfTrumps() const
{
    std::size_t nb = 0;
    for (Card* card: this->hand)
    {
        if (card->isTrump())
        {
            nb += 1;
        }
    }
    return nb;
}

Card* Player::getCard(size_t index)
{
    if (index >= this->getHandSize())
    {
        spdlog::error("Cannot access card at index {}: player '{}' has {} cards",
                      index, this->name, this->hand.size());
        throw std::invalid_argument("Index can't be bigger than the hand size");
    }

    return this->hand[index];
}

Bids Player::getBid() const
{
    return this->bid;
}

void Player::setBid(Bids bid)
{
    this->bid = bid;
}

/**
 * @brief Checks whether the player's hand contains the 1 of trumps.
 *
 * @return true if the hand contains the 1 of trumps, false otherwise.
 */
bool Player::hasOneOfTrump() const
{
    for (Card* card: this->hand)
    {
        if (card->isTrump() && card->getValue() == "1")
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Returns a text representation of the player.
 */
string Player::display() const
{
    string result = this->getName() + "\t";
    result += "Score: " + std::to_string(this->getScore()) + "\t";
    result += "Nombre cartes main: " + std::to_string(this->getHandSize()) + "\t";
    result += "Bid: " + to_string(this->getBid());
    return result;
}

/**
 * @brief Writes the player's text representation to a stream.
 */
std::ostream &operator<<(std::ostream &os, const Player &player)
{
    return os << player.display();
}
