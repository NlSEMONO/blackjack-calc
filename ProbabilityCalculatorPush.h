#include "ProbabilityCalculator.h"
using namespace std;

class ProbabilityCalculatorPush : public ProbabilityCalculator {
public:
	ProbabilityCalculatorPush(const map<char, int>& initialState, 
		function<int64_t(map<char, int>)> scoringFunction = [](map<char, int>) {return 0; });

	// writes probability of winning if player stands to file
	void writePushProbsToFile(const string& fileName) const;

protected:
	// function to handle busts
	virtual void performBust(const StateNode& curr, const vector<float>& cardProbability, const int cardId, const int64_t stateScore) override;

	// function to perform win probabilty calculation during recurrences
	virtual void resolveRecurrence(const StateNode& curr, const StateNode& nextState, const vector<float>& cardProbability, const int cardId, const int64_t currStateScore) override;

	// function to shove the queue
	virtual queue<StateNode> initializeQueue(set<StateNode>& inQueue) override;

	// Based on cardId, compute the next state and whether the dealer will bust
	//	curr - current state
	//	nextState - next state based on cardId
	// 	cardId - card being drawn
	virtual bool getNextState(StateNode& curr, StateNode& nextState, const int cardId) override;

	// Populate DAG determining which states depend on others and updates win probabilities for states
	// 	that can result in the dealer busting/the game ending
	virtual void setupDTMCCalculation() override;

private:
	map<int64_t, float> pushWinProbability[BUST][MAX_ACES+1][BUST][MAX_ACES+1];
};