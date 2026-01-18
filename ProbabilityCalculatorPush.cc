#include "ProbabilityCalculatorPush.h"
using namespace std;

ProbabilityCalculatorPush::ProbabilityCalculatorPush(const map<char, int>& initialState, 
	function<int64_t(map<char, int>)> scoringFunction) :
	ProbabilityCalculator(initialState, scoringFunction) {
	setupDTMCCalculation();
	cout << "here" << endl;
	runDTMCCalculation();
}

void ProbabilityCalculatorPush::performBust(const StateNode& curr, const vector<float>& cardProbability, const int cardId, const int64_t stateScore) {
	// we don't add to win probability if we bust
	// if (curr.playerCount == 21 && curr.playerAces == 0) cout << "hi" << endl;
}

void ProbabilityCalculatorPush::resolveRecurrence(const StateNode& curr, const StateNode& nextState, const vector<float>& cardProbability, const int cardId, const int64_t currStateScore) {
	const int64_t nextStateScore = scoringFunction(maskToMap(nextState.gameMask));
	pushWinProbability[curr.playerCount][curr.playerAces][curr.dealerCount][curr.dealerAces][currStateScore] += 
		max(winProbability[nextState.playerCount][nextState.playerAces][nextState.dealerCount][nextState.dealerAces][nextStateScore],
			pushWinProbability[nextState.playerCount][nextState.playerAces][nextState.dealerCount][nextState.dealerAces][nextStateScore]) * 
		cardProbability[cardId];
}

queue<ProbabilityCalculator::StateNode> ProbabilityCalculatorPush::initializeQueue(set<StateNode>& inQueue) {
	queue<StateNode> toProcess;
	for (uint8_t dealerCount = 0; dealerCount < BUST; ++dealerCount) {
		for (uint8_t dealerAces = 0; dealerAces <= MAX_ACES; ++dealerAces) {
			if (dealerAces == 0 || dealerCount >= 11) {
				// StateNode fields are: playerCount, dealerCount, playerAces, dealerAces, gameMask
				toProcess.push({0, dealerCount, 0, dealerAces, initialMask});
				inQueue.insert({0, dealerCount, 0, dealerAces, initialMask});
			}
		}
	}
	return toProcess;
}

bool ProbabilityCalculatorPush::getNextState(StateNode& curr, StateNode& nextState, const int cardId) {
	// increment count variables
	if (cardId == 1) {
		nextState.playerAces++;
		nextState.playerCount += 11;
	} else if (cardId >= 10)
		nextState.playerCount += 10;
	else nextState.playerCount += cardId;
	
	// forget about card counting if it's disabled (just want to test correctness)
	if (ENABLE_CARD_COUNT) {
		nextState.gameMask = curr.gameMask - (1 << 3 * (cardId - 1));
	}

	// perform bust checking
	// it should never be possible to bust if there is an ace that hasn't been decremented yet
	if (nextState.playerCount >= BUST && nextState.playerAces >= 1) {
		nextState.playerAces--;
		nextState.playerCount -= 10;
	}
	cout << (int) curr.playerCount << " " << (int) curr.playerAces << " " << (int) curr.dealerCount << " " << (int)curr.dealerAces<< endl;
	cout << (int) nextState.playerCount << " " << (int) nextState.playerAces << " " << (int) nextState.dealerCount << " " << (int)nextState.dealerAces<< endl;
	assert(nextState.playerAces <= 1);
	if (nextState.playerCount >= BUST) {
		return false;
	}
	return true;
}

void ProbabilityCalculatorPush::setupDTMCCalculation() {
	ProbabilityCalculator::setupDTMCCalculation();
	// for (uint8_t dealerCount = 0; dealerCount < BUST; ++dealerCount) {
	// 	for (uint8_t dealerAces = 0; dealerAces <= MAX_ACES; ++dealerAces) {
	// 		resolveNext.push({21, 0, dealerCount, dealerAces, initialMask});
	// 		resolveNext.push({21, 1, dealerCount, dealerAces, initialMask});
			
	// 	}
	// }
}

void ProbabilityCalculatorPush::writePushProbsToFile(const string& fileName) const {
	std::ofstream out(fileName);
    if (!out.is_open()) {
        throw std::runtime_error("Failed to open file.");
    }

	for (int playerCount = 0; playerCount < BUST; ++playerCount) {
		for (int playerAces = 0; playerAces <= MAX_ACES; ++playerAces) {
			for (int dealerCount = 0; dealerCount < BUST; ++dealerCount) {
				for (int dealerAces = 0; dealerAces <= MAX_ACES; ++dealerAces) {
					for (auto [score, prob] : pushWinProbability[playerCount][playerAces][dealerCount][dealerAces]) {
						out << playerCount << "," << playerAces << "," << dealerCount << "," << dealerAces << "," << score << "," << prob << '\n';
					}
				}
			}
		}
	}
	out.close();
}