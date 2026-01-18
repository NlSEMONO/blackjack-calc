#pragma once
#include <bits/stdc++.h>
using namespace std;

class ProbabilityCalculator {
protected:
	struct StateNode;
public:
	static constexpr int BITS_PER_RANK = 3;
	static constexpr int BITS_IN_RANK = 7;
	static constexpr int DEALER_STOP = 17;
	static constexpr int BUST = 22;
	static constexpr int MAX_ACES = 1;
	static constexpr bool ENABLE_CARD_COUNT = false;
	static constexpr bool INCLUDE_PUSH = true;

	// Construct a ProbabilityCalculator
	// 	initialState - counts of every rank of card, ie. {'A' : 2, '2' : 4, ... }
	//  scoringFunction - your card counting heuristic, will not card count if not specified
	ProbabilityCalculator();

	// Construct a ProbabilityCalculator
	// 	initialState - counts of every rank of card, ie. {'A' : 2, '2' : 4, ... }
	//  scoringFunction - your card counting heuristic, will not card count if not specified
	ProbabilityCalculator(const map<char, int>& initialState, 
		function<int64_t(map<char, int>)> scoringFunction = [](map<char, int>) {return 0; });

	// Converts map representation of map to its bitmask representation
	// 	deckAsMap - map representation of a deck
	static uint64_t mapToMask(const map<char, int>& deckAsMap);

	// Convert a mask representation of a deck to a map representation
	//	mask - the bitmask representing the deck
	static map<char, int> maskToMap(const uint64_t mask);

	// Convert a mask representation of a deck to the probability that each card is chosen
	//	mask - the bitmask reprenseting the deck
	static vector<float> maskToProbabilityFunc(const uint64_t mask);

	// maps integer to its character representation as a card
	static const vector<char> idToCard;
	
	// writes probability of winning if player stands to file
	void writeStandProbsToFile(const string& fileName) const;

protected:
	// function to handle busts
	virtual void performBust(const StateNode& curr, const vector<float>& cardProbability, const int cardId, const int64_t stateScore);

	// function to perform win probabilty calculation during recurrences
	virtual void resolveRecurrence(const StateNode& curr, const StateNode& nextState, const vector<float>& cardProbability, const int cardId, const int64_t currStateScore);

	virtual queue<StateNode> initializeQueue(set<StateNode>& inQueue);

	// Node containing information about a game state of blackjack
	struct StateNode {
		// player's running count
		uint8_t playerCount;
		// dealer's running count
		uint8_t dealerCount;
		// player's high ace count (between 0-1)
		uint8_t playerAces;
		// dealer's high ace count (between 0-1)
		uint8_t dealerAces;

		// bitmask containing state of the deck
		// it is formatted as follows:
		// [100 (3 bits for # of Ks)]...[100 (3 bits for # of 2s)][001 (3 bits for # aces)]
		uint64_t gameMask;

		bool operator<(const StateNode& other) const {
			if (playerCount != other.playerCount) return playerCount < other.playerCount;
			if (dealerCount != other.dealerCount) return dealerCount < other.dealerCount;
			if (playerAces != other.playerAces) return playerAces < other.playerAces;
			if (dealerAces != other.dealerAces) return dealerAces < other.dealerAces;
			return gameMask < other.gameMask;
		}
	};

	// probability of winning given player/dealer counts + if high ace is active
	map<int64_t, float> winProbability[BUST][MAX_ACES+1][BUST][MAX_ACES+1];

	// initial mask representation of the blackjack game state
	uint64_t initialMask;

	// maps a game state to a "score"
	function<int64_t(map<char, int>)> scoringFunction;

	// queue of DTMC states that can be resolved given the states that have already been found
	queue<StateNode> resolveNext;

	// Based on cardId, compute the next state and whether the dealer will bust
	//	curr - current state
	//	nextState - next state based on cardId
	// 	cardId - card being drawn
	virtual bool getNextState(StateNode& curr, StateNode& nextState, const int cardId);

	// Populate DAG determining which states depend on others and updates win probabilities for states
	// 	that can result in the dealer busting/the game ending
	virtual void setupDTMCCalculation();

	// After DAG has been populated, find win probabilities of non-leaf nodes
	void runDTMCCalculation();
private:
	// the processing order, ie. effectively a queue to determine what order to process
	// 	the blackjack states in
	vector<StateNode> processOrder;

	// maps a game state to all the states that could've came before it
	map<StateNode, vector<StateNode>> prevStates;

	// maps a game state to the number of ancestors left to calculate probabilities of
	map<StateNode, int> descendantsToProcess;
};