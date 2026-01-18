#include <bits/stdc++.h>
#include "ProbabilityCalculator.h"
#include "ProbabilityCalculatorPush.h"
using namespace std;

const string stand_prob_file_name = "stand_probs.csv";
const string push_prob_file_name = "push_probs.csv";

int main() {
    const map<char, int> standardDeck = []() {
        map<char, int> deck;
        for (int cardId = 1; cardId < ProbabilityCalculator::idToCard.size(); ++cardId) {
            deck[ProbabilityCalculator::idToCard[cardId]] = 4;
        }
        return deck;
    }();
    // ProbabilityCalculator probCalc{standardDeck};
    // probCalc.writeStandProbsToFile(stand_prob_file_name);
    
    ProbabilityCalculatorPush probCalc{standardDeck};
    probCalc.writeStandProbsToFile(stand_prob_file_name);
    probCalc.writePushProbsToFile(push_prob_file_name);
}
