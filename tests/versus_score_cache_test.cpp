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

int Recompute(Left4FixScore::VersusScoreCache &cache, int newTotalResult, bool teamsFlipped, int *calls = nullptr) {
	Left4FixScore::VersusRecomputeResult result = Left4FixScore::RecomputeVersusScore(
		cache, teamsFlipped, [newTotalResult, calls]() {
			if(calls) ++*calls;
			return newTotalResult;
		});
	return result.totalResult;
}

void RoundStart(Left4FixScore::VersusScoreCache &cache) {
	Left4FixScore::ResetVersusScoreState(cache, []() {});
}

void TestSecondHalfLowerScore() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 750, false);
	RoundStart(cache);
	ExpectEqual("750 then 42 percent flow with no survivors", Recompute(cache, 168, true), 168);
}

void TestSecondHalfSlightlyLowerScore() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 399, false);
	RoundStart(cache);
	ExpectEqual("399 then 380", Recompute(cache, 380, true), 380);
}

void TestSecondHalfHigherScoreStillWins() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 300, false);
	RoundStart(cache);
	ExpectEqual("300 then 450", Recompute(cache, 450, true), 450);
}

void TestHalfFlipWithoutRoundStartResetsCache() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 87, false);
	ExpectEqual("flip without round_start", Recompute(cache, 29, true), 29);
}

void TestLiveZeroFirstRecompute() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	Recompute(cache, 87, false);
	RoundStart(cache);

	int calls = 0;
	ExpectEqual("first live recompute accepts raw zero", Recompute(cache, 0, true, &calls), 0);
	ExpectEqual("first live recompute invokes callback", calls, 1);
	ExpectEqual("second live recompute accepts 29", Recompute(cache, 29, true, &calls), 29);
	ExpectEqual("second live recompute invokes callback", calls, 2);
}

void TestRecomputeCallbackRunsEveryTime() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	int calls = 0;
	Recompute(cache, 0, false, &calls);
	Recompute(cache, 87, false, &calls);
	RoundStart(cache);
	Recompute(cache, 0, true, &calls);
	Recompute(cache, 29, true, &calls);
	int lastResult = Recompute(cache, 20, true, &calls);

	ExpectEqual("recompute callback runs every time", calls, 5);
	ExpectEqual("monotonic cache remains active", lastResult, 29);
}

void TestScoreRemainsMonotonicWithinHalf() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	Recompute(cache, 0, false);
	ExpectEqual("initial score", Recompute(cache, 100, false), 100);
	ExpectEqual("lower recompute", Recompute(cache, 80, false), 100);
	ExpectEqual("higher recompute", Recompute(cache, 120, false), 120);
}

void TestBuffersClearOnlyOnRoundStart() {
	Left4FixScore::VersusScoreCache cache = MakeCache();
	int deathScore = 87;
	int clearCalls = 0;
	Left4FixScore::ResetVersusScoreState(cache, [&]() {
		++clearCalls;
		deathScore = 0;
	});
	ExpectEqual("round_start clears old events", deathScore, 0);
	ExpectEqual("round_start clears buffers once", clearCalls, 1);

	deathScore = 29;
	int recomputeCalls = 0;
	Left4FixScore::VersusRecomputeResult first = Left4FixScore::RecomputeVersusScore(
		cache, true, [&]() { ++recomputeCalls; return deathScore; });
	ExpectEqual("first recompute reads new-half event", first.totalResult, 29);
	ExpectEqual("first recompute invokes callback", recomputeCalls, 1);
	ExpectEqual("first recompute marks growth", first.increased, true);
	ExpectEqual("first recompute preserves new-half event", deathScore, 29);
	ExpectEqual("first recompute does not clear buffers", clearCalls, 1);

	Left4FixScore::VersusRecomputeResult second = Left4FixScore::RecomputeVersusScore(
		cache, true, [&]() { ++recomputeCalls; return deathScore; });
	ExpectEqual("second recompute keeps score", second.totalResult, 29);
	ExpectEqual("second recompute invokes callback", recomputeCalls, 2);
	ExpectEqual("equal score does not mark growth", second.increased, false);
	ExpectEqual("second recompute preserves new-half event", deathScore, 29);
	ExpectEqual("second recompute does not clear buffers", clearCalls, 1);
}

}

int main() {
	TestSecondHalfLowerScore();
	TestSecondHalfSlightlyLowerScore();
	TestSecondHalfHigherScoreStillWins();
	TestHalfFlipWithoutRoundStartResetsCache();
	TestLiveZeroFirstRecompute();
	TestRecomputeCallbackRunsEveryTime();
	TestScoreRemainsMonotonicWithinHalf();
	TestBuffersClearOnlyOnRoundStart();

	if(failures != 0) {
		std::printf("%d test(s) failed\n", failures);
		return 1;
	}

	std::puts("All tests passed");
	return 0;
}
