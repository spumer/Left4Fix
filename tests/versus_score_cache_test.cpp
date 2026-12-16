#include "../src/versus_score_cache.h"

#include <cstdio>

namespace {

int failures = 0;

void ExpectEqual(const char *scenario, int actual, int expected) {
	if(actual == expected) {
		std::printf("PASS: %s: %d\n", scenario, actual);
		return;
	}

	std::printf("FAIL: %s: expected %d, got %d\n", scenario, expected, actual);
	++failures;
}

Left4FixScore::VersusScoreCache MakeCache() {
	Left4FixScore::VersusScoreCache cache;
	Left4FixScore::ResetVersusScoreState(cache);
	return cache;
}

int Recompute(Left4FixScore::VersusScoreCache &cache, int newTotalResult, bool teamsFlipped) {
	Left4FixScore::BeginVersusRecompute(cache, teamsFlipped);
	return Left4FixScore::UpdateVersusScore(cache, newTotalResult);
}

void RoundStart(Left4FixScore::VersusScoreCache &cache) {
	Left4FixScore::ResetVersusScoreState(cache);
}

void TestSecondHalfLowerScoreAfterStaleRecompute() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 750, false);
	RoundStart(cache);
	Recompute(cache, 750, false);
	ExpectEqual("750 then 42 percent flow with no survivors", Recompute(cache, 168, true), 168);
}

void TestSecondHalfSlightlyLowerScore() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 399, false);
	RoundStart(cache);
	Recompute(cache, 399, false);
	ExpectEqual("399 then 380", Recompute(cache, 380, true), 380);
}

void TestSecondHalfHigherScoreStillWins() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 300, false);
	RoundStart(cache);
	Recompute(cache, 300, false);
	ExpectEqual("300 then 450", Recompute(cache, 450, true), 450);
}

void TestHalfFlipWithoutRoundStartResetsCache() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 750, false);
	ExpectEqual("flip without round_start", Recompute(cache, 168, true), 168);
}

void TestScoreRemainsMonotonicWithinHalf() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	ExpectEqual("initial score", Recompute(cache, 100, false), 100);
	ExpectEqual("lower recompute", Recompute(cache, 80, false), 100);
	ExpectEqual("higher recompute", Recompute(cache, 120, false), 120);
}

}

int main() {
	TestSecondHalfLowerScoreAfterStaleRecompute();
	TestSecondHalfSlightlyLowerScore();
	TestSecondHalfHigherScoreStillWins();
	TestHalfFlipWithoutRoundStartResetsCache();
	TestScoreRemainsMonotonicWithinHalf();

	if(failures != 0) {
		std::printf("%d test(s) failed\n", failures);
		return 1;
	}

	std::puts("All tests passed");
	return 0;
}
