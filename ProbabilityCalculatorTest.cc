#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <bits/stdc++.h>
#include "external/doctest.h"
#include "ProbabilityCalculator.h"
using namespace std;

void printMask(const uint64_t mask) {
	for (int i=0;i<64;++i) {
		int toPrint = (mask & (1LL << (63-i))) == 0 ? 0 : 1;
		cout << toPrint;
	}
	cout << '\n';
}

TEST_CASE("Testing the mapToMask function") {
    SUBCASE("default deck") {
        map<char, int> deck;
		for (auto c : ProbabilityCalculator::idToCard) {
			deck[c] = 4;
		}
		uint64_t bitsUsed = 0;
		for (int i=ProbabilityCalculator::idToCard.size()-1; i>=1; --i) {
			bitsUsed <<= ProbabilityCalculator::BITS_PER_RANK;
			bitsUsed += deck[ProbabilityCalculator::idToCard[i]];
		}
		printMask(bitsUsed);
		assert(ProbabilityCalculator::mapToMask(deck) == bitsUsed);
    }

	SUBCASE("non-default deck") {
        map<char, int> deck;
		for (auto c : ProbabilityCalculator::idToCard) {
			deck[c] = 4;
		}
		deck['T'] = 3;
		uint64_t bitsUsed = 0;
		for (int i=ProbabilityCalculator::idToCard.size()-1; i>=1; --i) {
			bitsUsed <<= ProbabilityCalculator::BITS_PER_RANK;
			bitsUsed += deck[ProbabilityCalculator::idToCard[i]];
		}
		printMask(bitsUsed);
		assert(ProbabilityCalculator::mapToMask(deck) == bitsUsed);
    }
}

TEST_CASE("Test maskToMap") {
	SUBCASE("default deck") {
		uint64_t bitsUsed = 0;
		for (int i=ProbabilityCalculator::idToCard.size()-1; i>=1; --i) {
			bitsUsed <<= ProbabilityCalculator::BITS_PER_RANK;
			bitsUsed += 4;
		}
		printMask(bitsUsed);
		map<char, int> deck = ProbabilityCalculator::maskToMap(bitsUsed);
		assert(deck.size() == 13);
		auto& idToCards = ProbabilityCalculator::idToCard;
		for (auto c : idToCards) {
			if (c == '\n') continue;
			assert(deck.count(c));
			assert(deck.at(c) == 4);
		}
    }

	SUBCASE("maskToMap(mapToMask(mask)) = mask") {
		map<char, int> deck;
		for (auto c : ProbabilityCalculator::idToCard) {
			deck[c] = 4;
		}
		map<char, int> deckAfterFuncs = ProbabilityCalculator::maskToMap(ProbabilityCalculator::mapToMask(deck));
		for (auto [card, count] : deck) {
			if (card == '\n') continue;
			assert(deckAfterFuncs.count(card));
			assert(deckAfterFuncs.at(card) == count);
		}
	}
}

TEST_CASE("Test maskToProbabilityFunc") {
	SUBCASE("default deck") {
		map<char, int> deck;
		for (auto c : ProbabilityCalculator::idToCard) {
			deck[c] = 4;
		}
		vector<float> result = ProbabilityCalculator::maskToProbabilityFunc(ProbabilityCalculator::mapToMask(deck));
		for (int cardId=1; cardId<ProbabilityCalculator::idToCard.size(); ++cardId) {
			assert(result[cardId] == 1.0f / 13);
		}
	}

	SUBCASE("non-default deck") {
		map<char, int> deck;
		for (auto c : ProbabilityCalculator::idToCard) {
			deck[c] = 4;
		}
		deck['T'] = 2;
		vector<float> result = ProbabilityCalculator::maskToProbabilityFunc(ProbabilityCalculator::mapToMask(deck));
		for (int cardId=1; cardId<ProbabilityCalculator::idToCard.size(); ++cardId) {
			if (ProbabilityCalculator::idToCard[cardId] == 'T') assert(result[cardId] == 2.0f / 50);
			else assert(result[cardId] == 4.0f / 50);
		}
	}
}