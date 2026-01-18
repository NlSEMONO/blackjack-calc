#include <bits/stdc++.h>
#include "ProbabilityCalculator.h"
using namespace std;

ProbabilityCalculator::ProbabilityCalculator() {}

ProbabilityCalculator::ProbabilityCalculator(const map<char, int>& initialState, 
											function<int64_t(map<char, int>)> scoringFunction) : 
	processOrder{}, prevStates{}, scoringFunction{scoringFunction} {
	this->initialMask = mapToMask(initialState);
	setupDTMCCalculation();
	runDTMCCalculation();
	cout << "base constructor" << endl;
}

uint64_t ProbabilityCalculator::mapToMask(const map<char, int>& deckAsMap) {
	uint64_t deckAsMask = 0;
	for (int cardId=idToCard.size()-1; cardId>=1; --cardId) {
		char c = idToCard[cardId];
		if (c == '\n') continue;
		// ensure that every state has a specified count
		assert(deckAsMap.count(c));
		deckAsMask <<= BITS_PER_RANK;
		deckAsMask += deckAsMap.at(c);
	}
	return deckAsMask;
}

map<char, int> ProbabilityCalculator::maskToMap(const uint64_t mask) {
	map<char, int> deckAsMap;
	uint64_t maskToProcess = mask;
	for (int cardId=1;cardId<idToCard.size();++cardId) {
		// and by the bits to keep
		deckAsMap[idToCard[cardId]] = maskToProcess & BITS_IN_RANK;
		maskToProcess >>= BITS_PER_RANK;
	}
	return deckAsMap;
}

vector<float> ProbabilityCalculator::maskToProbabilityFunc(const uint64_t mask) {
	vector<int> counts;
	vector<float> probabilities;
	probabilities.reserve(idToCard.size());
	counts.reserve(idToCard.size());
	counts.push_back(0);
	probabilities.push_back(0);
	uint64_t maskToProcess = mask;

	int totalCards = 0;
	for (int cardId=1;cardId<idToCard.size();++cardId) {
		// and by the bits to keep
		int cardCount = maskToProcess & BITS_IN_RANK;
		totalCards += cardCount;
		counts.push_back(cardCount);
		maskToProcess >>= BITS_PER_RANK;
	}
	for (int cardId=1;cardId<idToCard.size();++cardId) {
		probabilities.push_back(counts[cardId] * 1.0f / totalCards);
	}
	return probabilities;
}

bool ProbabilityCalculator::getNextState(StateNode& curr, StateNode& nextState, const int cardId) {
	// increment count variables
	if (cardId == 1) {
		nextState.dealerAces++;
		nextState.dealerCount += 11;
	} else if (cardId >= 10)
		nextState.dealerCount += 10;
	else nextState.dealerCount += cardId;
	
	// forget about card counting if it's disabled (just want to test correctness)
	if (ENABLE_CARD_COUNT) {
		nextState.gameMask = curr.gameMask - (1 << 3 * (cardId - 1));
	}

	// perform bust checking
	// it should never be possible to bust if there is an ace that hasn't been decremented yet
	if (nextState.dealerCount >= BUST && nextState.dealerAces >= 1) {
		nextState.dealerAces--;
		nextState.dealerCount -= 10;
	} else if (nextState.dealerCount >= BUST) {
		return false;
	}
	return true;
}

void ProbabilityCalculator::performBust(const StateNode& curr, const vector<float>& cardProbability, const int cardId, const int64_t stateScore) {
	winProbability[curr.playerCount][curr.playerAces][curr.dealerCount][curr.dealerAces][stateScore]
		+= cardProbability[cardId];
}

void ProbabilityCalculator::resolveRecurrence(const StateNode& curr, const StateNode& nextState, const vector<float>& cardProbability, const int cardId, const int64_t currStateScore) {
	const int64_t nextStateScore = scoringFunction(maskToMap(nextState.gameMask));
	winProbability[curr.playerCount][curr.playerAces][curr.dealerCount][curr.dealerAces][currStateScore] += 
		winProbability[nextState.playerCount][nextState.playerAces][nextState.dealerCount][nextState.dealerAces][nextStateScore] * 
		cardProbability[cardId];
}

queue<ProbabilityCalculator::StateNode> ProbabilityCalculator::initializeQueue(set<StateNode>& inQueue) {
	queue<StateNode> toProcess;
	for (uint8_t playerCount = 0; playerCount < BUST; ++playerCount) {
		for (uint8_t playerAces = 0; playerAces <= MAX_ACES; ++playerAces) {
			if (playerAces == 0 || playerCount >= 11) {
				// StateNode fields are: playerCount, dealerCount, playerAces, dealerAces, gameMask
				toProcess.push({playerCount, 0, playerAces, 0, initialMask});
				inQueue.insert({playerCount, 0, playerAces, 0, initialMask});
			}
		}
	}
	return toProcess;
}

void ProbabilityCalculator::writeStandProbsToFile(const string& fileName) const {
	std::ofstream out(fileName);
    if (!out.is_open()) {
        throw std::runtime_error("Failed to open file.");
    }

	for (int playerCount = 0; playerCount < BUST; ++playerCount) {
		for (int playerAces = 0; playerAces <= MAX_ACES; ++playerAces) {
			for (int dealerCount = 0; dealerCount < BUST; ++dealerCount) {
				for (int dealerAces = 0; dealerAces <= MAX_ACES; ++dealerAces) {
					for (auto [score, prob] : winProbability[playerCount][playerAces][dealerCount][dealerAces]) {
						out << playerCount << "," << playerAces << "," << dealerCount << "," << dealerAces << "," << score << "," << prob << '\n';
					}
				}
			}
		}
	}
	out.close();
}

void ProbabilityCalculator::setupDTMCCalculation() {
	set<StateNode> inQueue;
	queue<StateNode> toProcess = initializeQueue(inQueue);
	while (!toProcess.empty()) {
		auto curr = toProcess.front();
		toProcess.pop();
		int stateScore = scoringFunction(maskToMap(curr.gameMask));
		// determine if player/dealer won here
		if (curr.dealerCount >= DEALER_STOP) {
			// decrement descendant count for ancestor states
			for (auto& prevState : prevStates[curr]) {
				descendantsToProcess[prevState]--;
				if (descendantsToProcess[prevState] == 0) {
					resolveNext.push(prevState);
				}
			}
			// check if player won/pushed
			if (curr.playerCount > curr.dealerCount || (INCLUDE_PUSH && curr.playerCount == curr.dealerCount)) {
				winProbability[curr.playerCount][curr.playerAces][curr.dealerCount][curr.dealerAces][stateScore] = 1;
			} else {
				winProbability[curr.playerCount][curr.playerAces][curr.dealerCount][curr.dealerAces][stateScore] = 0;
			}
		} else {
			// see what happens if every card is drawn
			vector<float> cardProbability = maskToProbabilityFunc(curr.gameMask);
			bool canResolve = true;
			for (int cardId=1; cardId<idToCard.size(); ++cardId) {
				// verify that there is at least one card of the current rank
				const uint64_t bitsInRank = BITS_IN_RANK << (3 * (cardId - 1));
				if ((bitsInRank & curr.gameMask) == 0) continue;
				auto nextState = curr;
				
				// check if busting
				if (!getNextState(curr, nextState, cardId)) {
					performBust(curr, cardProbability, cardId, stateScore);
				} else if (!winProbability[nextState.dealerCount][nextState.dealerAces][nextState.dealerCount][nextState.dealerAces].count(nextState.gameMask)) {
					// update maps and enqueue if the state is valid
					if (!prevStates.count(nextState)) prevStates[nextState] = {};
					prevStates[nextState].push_back(curr);
					descendantsToProcess[curr]++;
					if (!inQueue.count(nextState)) toProcess.push(nextState), inQueue.insert(nextState);
					canResolve = false;
				}
			}
			if (canResolve) {
				resolveNext.push(curr);
			}
		}
	}
}

const vector<char> ProbabilityCalculator::idToCard = {'\n', 'A', '2', '3', '4', '5', '6', '7', '8', '9', 'T', 'J', 'Q', 'K'};
void ProbabilityCalculator::runDTMCCalculation() {
	cout << resolveNext.size() << endl;
	while (!resolveNext.empty()) {
		auto curr = resolveNext.front();
		resolveNext.pop();
		cout << (int) curr.playerCount << " " << (int) curr.playerAces << " " << (int) curr.dealerCount << " " << (int)curr.dealerAces<< endl;
		vector<float> cardProbability = maskToProbabilityFunc(curr.gameMask);
		int64_t currStateScore = scoringFunction(maskToMap(curr.gameMask));

		// try to draw every card
		for (int cardId = 1; cardId < idToCard.size(); ++cardId) {
			// verify that there is at least one card of the current rank
			const uint64_t bitsInRank = BITS_IN_RANK << (3 * (cardId - 1));
			if ((bitsInRank & curr.gameMask) == 0) continue;
			auto nextState = curr;

			// for non-bust outcomes, resolve the win probability
			if (getNextState(curr, nextState, cardId)) {
				resolveRecurrence(curr, nextState, cardProbability, cardId, currStateScore);
			}
		}
		// enqueue descendants that are now ready to be resolved, as curr's probability has been found
		for (auto& prevState : prevStates[curr]) {
			descendantsToProcess[prevState]--;
			if (descendantsToProcess[prevState] == 0) {
				resolveNext.push(prevState);
			}
		}
	}
	cout << "DONE" << endl;
}
