#ifndef LEFT4FIX_VERSUS_SCORE_CACHE_H_
#define LEFT4FIX_VERSUS_SCORE_CACHE_H_

namespace Left4FixScore {

struct VersusScoreCache {
	int totalResult;
	bool halfInitialized;
	bool teamsFlipped;
	bool skipNextRecompute;
};

struct VersusRecomputeResult {
	int totalResult;
	bool increased;
};

template <typename ClearBuffers>
void ResetVersusScoreState(VersusScoreCache &cache, ClearBuffers clearBuffers) {
	cache.totalResult = 0;
	cache.halfInitialized = false;
	cache.teamsFlipped = false;
	cache.skipNextRecompute = true;
	clearBuffers();
}

template <typename Recompute>
VersusRecomputeResult RecomputeVersusScore(VersusScoreCache &cache, bool teamsFlipped, Recompute recompute) {
	VersusRecomputeResult result = {0, false};
	bool newHalf = !cache.halfInitialized || cache.teamsFlipped != teamsFlipped;
	if(newHalf) {
		cache.totalResult = 0;
		cache.halfInitialized = true;
		cache.teamsFlipped = teamsFlipped;
		cache.skipNextRecompute = true;
	}

	// The first call after a boundary can still describe the previous half.
	if(cache.skipNextRecompute) {
		cache.skipNextRecompute = false;
		result.totalResult = cache.totalResult;
		return result;
	}

	int newTotalResult = recompute();
	if(newTotalResult > cache.totalResult) {
		cache.totalResult = newTotalResult;
		result.increased = true;
	}

	result.totalResult = cache.totalResult;
	return result;
}

}

#endif
