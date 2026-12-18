#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <algorithm>
#include <random>
#include <iomanip>
#include <cmath>
using namespace std;

struct Card {
    int rank;
    string suit;
};

struct Hand {
    vector<Card> cards;
    double bet = 10;
    bool splitHand = false;
};

using Counts = array<int, 10>;

// a single deck has 13 ranks and 4 suits
vector<Card> makeDeck() {
    vector<Card> deck;
    string suits[] = {"Hearts", "Diamonds", "Clubs", "Spades"};
    for (string suit : suits) {
        for (int rank = 1; rank <= 13; rank++) {
            deck.push_back({rank, suit});
        }
    }
    return deck;
}

int cardValue(Card card) {
    return min(card.rank, 10);
}

string cardName(Card card) {
    string name;
    if (card.rank == 1) name = "A";
    else if (card.rank == 11) name = "J";
    else if (card.rank == 12) name = "Q";
    else if (card.rank == 13) name = "K";
    else name = to_string(card.rank);
    return name + " of " + card.suit;
}

Card drawCard(vector<Card>& deck) {
    Card card = deck.back();
    deck.pop_back();
    return card;
}

// aces start at 1 and one can count as 11 if it fits
int total(const vector<Card>& cards) {
    int sum = 0;
    bool ace = false;
    for (Card card : cards) {
        sum += cardValue(card);
        if (card.rank == 1) ace = true;
    }
    if (ace && sum + 10 <= 21) sum += 10;
    return sum;
}

bool blackjack(const Hand& hand) {
    return !hand.splitHand && hand.cards.size() == 2 &&
           total(hand.cards) == 21;
}

void printHand(const vector<Card>& cards) {
    for (Card card : cards)
        cout << cardName(card) << "  ";
    cout << "(total: " << total(cards) << ")\n";
}

// counts of unseen cards include the dealer's hidden card
Counts unseenCards(const vector<Hand>& hands, Card upCard) {
    Counts counts = {4, 4, 4, 4, 4, 4, 4, 4, 4, 16};
    counts[cardValue(upCard) - 1]--;
    for (const Hand& hand : hands) {
        for (Card card : hand.cards)
            counts[cardValue(card) - 1]--;
    }
    return counts;
}

int remainingCards(const Counts& counts) {
    int n = 0;
    for (int count : counts) n += count;
    return n;
}

// calculate the chance of a win for every possible dealer draw
double dealerChance(int playerTotal, bool playerBlackjack,
                    int dealerSum, int aces, int dealerCardCount,
                    Counts& counts) {
    int dealerTotal = dealerSum;
    if (aces > 0 && dealerSum + 10 <= 21)
        dealerTotal += 10;

    // a natural blackjack takes priority over an ordinary 21
    if (dealerCardCount == 2 && dealerTotal == 21) return 0.0;
    if (dealerCardCount >= 2 && playerBlackjack) return 1.0;
    if (dealerTotal > 21) return 1.0;
    if (dealerCardCount >= 2 && dealerTotal >= 17)
        return playerTotal > dealerTotal ? 1.0 : 0.0;

    int n = remainingCards(counts);
    if (n == 0)
        return playerTotal > dealerTotal ? 1.0 : 0.0;

    double chance = 0.0;
    for (int value = 1; value <= 10; value++) {
        int count = counts[value - 1];
        if (count == 0) continue;

        double weight = static_cast<double>(count) / n;
        counts[value - 1]--;

        chance += weight * dealerChance(
            playerTotal, playerBlackjack, dealerSum + value,
            aces + (value == 1), dealerCardCount + 1, counts);

        counts[value - 1]++;
    }
    return chance;
}

double winIfStand(const Hand& hand, Card upCard, Counts counts) {
    int playerTotal = total(hand.cards);
    if (playerTotal > 21) return 0.0;

    return dealerChance(playerTotal, blackjack(hand),
                        cardValue(upCard), upCard.rank == 1, 1, counts);
}

// probability of taking exactly one card and then standing
double winIfHit(const Hand& hand, Card upCard, Counts counts) {
    int n = remainingCards(counts);
    if (n <= 1) return 0.0;
    double chance = 0.0;
    Hand nextHand = hand;

    for (int value = 1; value <= 10; value++) {
        int count = counts[value - 1];
        if (count == 0) continue;

        double weight = static_cast<double>(count) / n;
        counts[value - 1]--;
        nextHand.cards.push_back({value, ""});

        chance += weight * winIfStand(nextHand, upCard, counts);

        nextHand.cards.pop_back();
        counts[value - 1]++;
    }
    return chance;
}

void showOdds(const vector<Hand>& hands, int index, Card upCard,
              bool canHit) {
    Counts counts = unseenCards(hands, upCard);
    const Hand& hand = hands[index];

    cout << "Win probability if you stand: "
         << winIfStand(hand, upCard, counts) * 100 << "%\n";
    if (canHit && total(hand.cards) < 21 && !blackjack(hand))
        cout << "Win probability if you hit once, then stand: "
             << winIfHit(hand, upCard, counts) * 100 << "%\n";
}

// check the actual result and return the change in practice points
double settle(const Hand& hand, const vector<Card>& dealer) {
    int playerTotal = total(hand.cards);
    int dealerTotal = total(dealer);
    bool playerBJ = blackjack(hand);
    bool dealerBJ = dealer.size() == 2 && dealerTotal == 21;

    if (playerTotal > 21) return -hand.bet;
    if (playerBJ && dealerBJ) return 0;
    if (dealerBJ) return -hand.bet;
    if (playerBJ) return 1.5 * hand.bet;
    if (dealerTotal > 21 || playerTotal > dealerTotal) return hand.bet;
    if (playerTotal == dealerTotal) return 0;
    return -hand.bet;
}

void playRound(mt19937& rng, double& points) {
    vector<Card> deck = makeDeck();
    shuffle(deck.begin(), deck.end(), rng);

    vector<Hand> hands(1);
    vector<Card> dealer;
    hands[0].cards.push_back(drawCard(deck));
    dealer.push_back(drawCard(deck));
    hands[0].cards.push_back(drawCard(deck));
    dealer.push_back(drawCard(deck));

    cout << "\nDealer: " << cardName(dealer[0]) << "  [hidden]\n";

    for (int i = 0; i < static_cast<int>(hands.size()); i++) {
        bool splitAces = hands[i].splitHand && hands[i].cards[0].rank == 1;
        cout << "\nPlayer hand " << i + 1 << ": ";
        printHand(hands[i].cards);
        showOdds(hands, i, dealer[0], !splitAces);

        while (total(hands[i].cards) < 21 && !splitAces) {
            bool canDouble = hands[i].cards.size() == 2;
            bool canSplit = hands.size() == 1 && canDouble &&
                hands[i].cards[0].rank == hands[i].cards[1].rank;

            cout << "H = hit, S = stand";
            if (canDouble) cout << ", D = double";
            if (canSplit) cout << ", P = split";
            cout << ": ";

            string choice;
            if (!(cin >> choice)) return;
            if (choice == "s" || choice == "S") break;

            if (choice == "h" || choice == "H" ||
                ((choice == "d" || choice == "D") && canDouble)) {
                bool doubling = choice == "d" || choice == "D";
                if (doubling) hands[i].bet *= 2;

                hands[i].cards.push_back(drawCard(deck));
                cout << "Updated player hand " << i + 1 << ": ";
                printHand(hands[i].cards);
                showOdds(hands, i, dealer[0], !doubling);

                if (doubling) break;
            }
            else if ((choice == "p" || choice == "P") && canSplit) {
                Hand second;
                second.splitHand = true;
                second.cards.push_back(hands[i].cards.back());
                hands[i].cards.pop_back();
                hands[i].splitHand = true;
                hands[i].cards.push_back(drawCard(deck));
                second.cards.push_back(drawCard(deck));
                hands.push_back(second);
                splitAces = hands[i].cards[0].rank == 1;

                cout << "First split hand: ";
                printHand(hands[0].cards);
                cout << "Second split hand: ";
                printHand(hands[1].cards);
                showOdds(hands, i, dealer[0], !splitAces);
            }
            else {
                cout << "Invalid choice. Try again.\n";
            }
        }
    }

    cout << "\nDealer reveals: ";
    printHand(dealer);

    bool needsDealer = false;
    for (const Hand& hand : hands) {
        if (total(hand.cards) <= 21 && !blackjack(hand))
            needsDealer = true;
    }

    while (needsDealer && total(dealer) < 17) {
        dealer.push_back(drawCard(deck));
        cout << "Dealer hits: ";
        printHand(dealer);
    }

    cout << "\nResults:\n";
    for (int i = 0; i < static_cast<int>(hands.size()); i++) {
        double change = settle(hands[i], dealer);
        cout << "Hand " << i + 1 << ": ";
        if (change > 0) cout << "Win (+" << change << " points)";
        else if (change == 0) cout << "Push";
        else cout << "Loss (" << change << " points)";
        cout << "\n";
        points += change;
    }
    cout << "Session net points: " << points << "\n";
}

// fixed test cases check the math without relying on a random deal
int runTests() {
    Card ace = {1, "Hearts"};
    Card ten = {10, "Clubs"};
    Card five = {5, "Spades"};
    Card six = {6, "Clubs"};
    Card seven = {7, "Diamonds"};
    Hand natural{{ace, ten}};
    Hand sixteen{{ten, six}};
    Hand eleven{{five, six}};
    Hand twentyOne{{ten, six, five}};
    Hand bust{{ten, ten, five}};
    Counts singleTen = {};
    singleTen[9] = 1;
    Counts twoRanks = {};
    twoRanks[0] = 1;
    twoRanks[9] = 1;
    Counts visible = unseenCards({sixteen}, seven);

    bool passed = makeDeck().size() == 52 &&
        total({ace, ace, ten}) == 12 &&
        total({ace, six}) == 17 &&
        blackjack(natural) && !blackjack(twentyOne) &&
        remainingCards(visible) == 49 &&
        visible[9] == 15 && visible[5] == 3 && visible[6] == 3 &&
        winIfStand(bust, seven, visible) == 0 &&
        winIfStand(natural, ace, singleTen) == 0 &&
        winIfStand(twentyOne, seven, singleTen) == 1 &&
        abs(winIfStand(natural, ten, twoRanks) - 0.5) < 0.000001 &&
        abs(winIfHit(eleven, seven, twoRanks) - 0.5) < 0.000001 &&
        settle(natural, {ten, seven}) == 15 &&
        settle(natural, {ace, ten}) == 0 &&
        settle(twentyOne, {ace, ten}) == -10 &&
        settle(bust, {ten, ten, five}) == -10 &&
        settle(sixteen, {ten, six}) == 0;

    cout << (passed ? "All fixed tests passed.\n" : "A test failed.\n");
    return passed ? 0 : 1;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--test")
        return runTests();

    mt19937 rng(random_device{}());
    double points = 0;
    string again = "y";
    cout << fixed << setprecision(2);
    cout << "House Advantage - Blackjack\n";
    cout << "Practice points only. Each hand starts with a 10-point bet.\n";

    while (again == "y" || again == "Y") {
        playRound(rng, points);
        if (!cin) break;
        cout << "\nPlay another round? (y/n): ";
        if (!(cin >> again)) break;
    }
    cout << "Thanks for playing!\n";
    return 0;
}
