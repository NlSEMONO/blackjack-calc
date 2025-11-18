#include <bits/stdc++.h>
using namespace std;

const string win_prob_file_name = "win_probs.csv";
// 22 = bust
const int MAX_SUM = 22;
// two aces acting as 11s guarantees a bust
const int ACE_MAX = 2;
const int DEALER_MIN = 17;
const int BLACKJACK = 21;
const int MIN_NXT = 2; // min transition = 2
const int MAX_NXT = 11; // max transition = 11
const int LOW_ACE_VAL = 1;
// const bool INCLUDE_PUSH = true;

// probability of winning
float win_probability[MAX_SUM][MAX_SUM][ACE_MAX][ACE_MAX];
// probability of pushing
float push_probability[MAX_SUM][MAX_SUM][ACE_MAX][ACE_MAX];
// next_map[val] = probability that val is added to total
float next_map[MAX_NXT + 1];

void write4DToCSV(const std::string &filename,
                  float arr[][MAX_SUM][ACE_MAX][ACE_MAX])
{
    std::ofstream out(filename);
    if (!out.is_open()) {
        throw std::runtime_error("Failed to open file.");
    }

    for (int i = 0; i < MAX_SUM; i++) {
        for (int j = 0; j < MAX_SUM; j++) {
            for (int k = 0; k < ACE_MAX; k++) {
                for (int l = 0; l < ACE_MAX; l++) {

                    // write 5 columns
                    out << i << "," << j << "," << k << "," << l << ",";
                    out << arr[i][j][k][l] << "\n";
                }
            }
        }
    }
}

int main() {
	// for now, we're assuming uniform distribution with endless supply of aces
	for (int i=MIN_NXT;i<=MAX_NXT;++i) next_map[i] =  1.0L / 13;
	next_map[10] = 4.0L / 13;
	cout << next_map[10] << endl;
	
	memset(win_probability, 0, (MAX_SUM * MAX_SUM * ACE_MAX * ACE_MAX) * sizeof(float));
	memset(push_probability, 0, (MAX_SUM * MAX_SUM * ACE_MAX * ACE_MAX) * sizeof(float));

	// initialize win/push probabilities
	for (int player_aces=0;player_aces<ACE_MAX;++player_aces) {
		for (int dealer_aces=0;dealer_aces<ACE_MAX;++dealer_aces) {
			for (int dealer = DEALER_MIN; dealer <= BLACKJACK; ++dealer) {
				for (int player = DEALER_MIN; player <= BLACKJACK; ++player) {
					if (dealer < player) {
						win_probability[player][dealer][player_aces][dealer_aces] = 1.0L;
					} else if (dealer == player) {
						push_probability[player][dealer][player_aces][dealer_aces] = 1.0L;
					}
				}
			}	
		}	
	}

	// do dp to find win/push probabilities of player standing
	for (int player=0;player<=BLACKJACK;++player) {
		for (int p_aces=0;p_aces<ACE_MAX;++p_aces) {
			// you can't have an ace and be less than MAX
			if (p_aces > 0 && player < MAX_NXT) continue;
			for (int d_aces=0;d_aces<ACE_MAX;++d_aces) {
				for (int dealer=DEALER_MIN-1;dealer>15;--dealer) {
					// you can't have an ace and be less than MAX
					if (d_aces > 0 && dealer < MAX_NXT) continue;
					for (int next_card=MIN_NXT;next_card<=MAX_NXT;++next_card) {
						if (dealer + next_card > BLACKJACK) {
							// if busting, see if its an ace
							if (next_card == MAX_NXT && dealer + LOW_ACE_VAL <= BLACKJACK) {
								win_probability[player][dealer][p_aces][d_aces] += 
									next_map[next_card] * win_probability[player][dealer + LOW_ACE_VAL][p_aces][d_aces];
							}
							// or if there was previously an ace, try to make it a low ace
							else if (dealer - MAX_NXT + LOW_ACE_VAL + next_card <= BLACKJACK && d_aces > 0) {
								int val_after_ace_shrink = dealer - MAX_NXT + LOW_ACE_VAL + next_card;
								win_probability[player][dealer][p_aces][d_aces] += 
									next_map[next_card] * win_probability[player][val_after_ace_shrink][p_aces][d_aces - 1];
							}
							// or if its stacked aces
							else if (dealer - MAX_NXT + LOW_ACE_VAL * 2 <= BLACKJACK && next_card == MAX_NXT && d_aces > 0) {
								int next_val = dealer - MAX_NXT + LOW_ACE_VAL * 2;
								win_probability[player][dealer][p_aces][d_aces] += 
									next_map[next_card] * win_probability[player][next_val][p_aces][d_aces - 1];
							}
							// dealer bust
							else {
								win_probability[player][dealer][p_aces][d_aces] += 
									next_map[next_card];
							}
						}
						// check for an ace
						else if (next_card == MAX_NXT) {
							win_probability[player][dealer][p_aces][d_aces] +=
								next_map[next_card] * win_probability[player][dealer+next_card][p_aces][d_aces + 1];
						} 
						// it's not an ace and total <= BLACKJACK
						else {
							win_probability[player][dealer][p_aces][d_aces] +=
								next_map[next_card] * win_probability[player][dealer+next_card][p_aces][d_aces];
						}
						cout << "nxt_card: " << next_card << " " << win_probability[player][dealer][p_aces][d_aces] << endl;
					}
					cout << player << " " << dealer << " " << p_aces << " " << d_aces << endl;
					cout << "----------------------" << endl;
				}
			}
		}
	}

	write4DToCSV(win_prob_file_name, win_probability);
}