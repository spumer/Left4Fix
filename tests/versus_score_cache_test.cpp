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
	Left4FixScore::ResetVersusScoreState(cache, []() {});
	return cache;
}

int Recompute(Left4FixScore::VersusScoreCache &cache, int newTotalResult, bool teamsFlipped) {
	Left4FixScore::VersusRecomputeResult result = Left4FixScore::RecomputeVersusScore(
		cache, teamsFlipped, [newTotalResult]() { return newTotalResult; });
	return result.totalResult;
}

void RoundStart(Left4FixScore::VersusScoreCache &cache) {
	Left4FixScore::ResetVersusScoreState(cache, []() {});
}

void TestSecondHalfLowerScoreAfterStaleRecompute() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 750, false);
	RoundStart(cache);
	Recompute(cache, 750, false);
	Recompute(cache, 750, true);
	ExpectEqual("750 then 42 percent flow with no survivors", Recompute(cache, 168, true), 168);
}

void TestSecondHalfSlightlyLowerScore() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 399, false);
	RoundStart(cache);
	Recompute(cache, 399, false);
	Recompute(cache, 399, true);
	ExpectEqual("399 then 380", Recompute(cache, 380, true), 380);
}

void TestSecondHalfHigherScoreStillWins() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 300, false);
	RoundStart(cache);
	Recompute(cache, 300, false);
	Recompute(cache, 300, true);
	ExpectEqual("300 then 450", Recompute(cache, 450, true), 450);
}

void TestHalfFlipWithoutRoundStartResetsCache() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 750, false);
	Recompute(cache, 750, true);
	ExpectEqual("flip without round_start", Recompute(cache, 168, true), 168);
}

void TestScoreRemainsMonotonicWithinHalf() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	ExpectEqual("initial score", Recompute(cache, 100, false), 100);
	ExpectEqual("lower recompute", Recompute(cache, 80, false), 100);
	ExpectEqual("higher recompute", Recompute(cache, 120, false), 120);
}

void TestFlipBeforeFirstPostRoundStartRecompute() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 750, false);
	RoundStart(cache);
	Recompute(cache, 750, true);
	ExpectEqual("stale flip after round_start", Recompute(cache, 168, true), 168);
}

void TestNewHalfEventsSurviveFlip() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 750, false);

	int deathScore = 750;
	Left4FixScore::ResetVersusScoreState(cache, [&deathScore]() { deathScore = 0; });
	ExpectEqual("round_start clears old events", deathScore, 0);
	Recompute(cache, 750, false);

	deathScore = 168;
	int recomputeCalls = 0;
	Left4FixScore::VersusRecomputeResult skipped = Left4FixScore::RecomputeVersusScore(
		cache, true, [&]() { ++recomputeCalls; return deathScore; });
	ExpectEqual("flip discards transitional score", skipped.totalResult, 0);
	ExpectEqual("flip skips production recompute", recomputeCalls, 0);
	ExpectEqual("flip does not mark stale growth", skipped.increased, false);
	ExpectEqual("new-half death event survives flip", deathScore, 168);

	Left4FixScore::VersusRecomputeResult accepted = Left4FixScore::RecomputeVersusScore(
		cache, true, [&]() { ++recomputeCalls; return deathScore; });
	ExpectEqual("new-half event reaches next recompute", accepted.totalResult, 168);
	ExpectEqual("genuine recompute runs once", recomputeCalls, 1);
	ExpectEqual("genuine new-half score marks growth", accepted.increased, true);
	ExpectEqual("accepted recompute preserves death event", deathScore, 168);
}

}

int main() {
	TestSecondHalfLowerScoreAfterStaleRecompute();
	TestSecondHalfSlightlyLowerScore();
	TestSecondHalfHigherScoreStillWins();
	TestHalfFlipWithoutRoundStartResetsCache();
	TestScoreRemainsMonotonicWithinHalf();
	TestFlipBeforeFirstPostRoundStartRecompute();
	TestNewHalfEventsSurviveFlip();

	if(failures != 0) {
		std::printf("%d test(s) failed\n", failures);
		return 1;
	}

	std::puts("All tests passed");
	return 0;
}
