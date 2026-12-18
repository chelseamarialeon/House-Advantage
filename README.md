# House-Advantage
CIS7 Discrete Structures Blackjack Project
House Advantage - Blackjack
CIS7 Discrete Structures Course Project, Case #4

Author: Chelsea Leon
Team Name: House Advantage
Publication Date: December 17, 2026
Project Description
This project is a C++ blackjack simulator that uses a standard deck of 52 cards. The player competes against a dealer and can hit, stand, double down, or split a pair when allowed. The program displays the hands and calculates the probability of winning before and after a player draws a card.

The purpose of the project is to demonstrate how discrete structures and probability can be applied to a card game. The game uses practice points only.
Programming Approach
- A vector stores the deck, and the deck is shuffled at the start of each round.
- An array tracks how many cards of each value are still unseen.
- Conditional statements handle game decisions, aces, and win, loss, or tie outcomes.
- Conditional probability is calculated by dividing the number of unseen cards of a particular value by the total number of unseen cards.
- A recursive function considers possible dealer draws and their probabilities to calculate the chance of winning if the player stands. It also calculates the probability of winning after one more hit followed by standing.
The percentages are recalculated when the player receives a new card and are not hard-coded. The dealer's hidden card is included among the unseen cards until it is revealed.
How to Run
A C++ compiler that supports C++17 is required. From the repository's main folder, compile the program:
g++ -std=c++17 src/blackjack.cpp -o blackjack
Run the compiled program on Linux or macOS:
./blackjack
On Windows PowerShell, compile with g++ -std=c++17 src/blackjack.cpp -o blackjack.exe, then run:
.\blackjack.exe
Choose an action when prompted:
- H: Hit
- S: Stand
- D: Double (when available)
- P: Split (when available)
After the dealer finishes, the program displays the result and the net practice points. Enter Y to play again or N to exit.
Testing
The program includes fixed tests for deck size, card totals, ace handling, payouts, and the probability calculations. To run the tests on Linux or macOS:
./blackjack --test
On Windows use .\blackjack.exe --test.
Limitations
The program supports one player and one dealer, a single split per round, and a fixed starting bet of 10 practice points. It does not include insurance, surrender, or an early dealer blackjack check. The hit-and-stand probability assumes exactly one more card followed by standing, rather than every possible future decision.
Source Code
The C++ source file is located at src/blackjack.cpp.
