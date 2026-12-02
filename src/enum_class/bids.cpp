#include <iostream>
#include <string_view>

#include "./bids.h"

/**
 * @brief Converts a bid to its text name.
 *
 * @return The bid name, or "Unknown" for an unsupported value.
 */
std::string to_string(Bids bid) {
    switch (bid) {
        case Bids::None:              return "None";
        case Bids::Small:             return "Small";
        case Bids::Guard:             return "Guard";
        case Bids::Guard_without_dog: return "Guard without dog";
        case Bids::Guard_against_dog: return "Guard against dog";
    }
    return "Unknown";
}

/**
 * @brief Writes a bid name to a stream.
 *
 * @return The updated output stream.
 */
std::ostream& operator<<(std::ostream& os, Bids bid) {
    return os << to_string(bid);
}