#ifndef LEFT4FIX_VERSUS_SCORE_CACHE_H_
#define LEFT4FIX_VERSUS_SCORE_CACHE_H_

namespace Left4FixScore {

struct VersusScoreCache {
	int totalResult;
	bool halfInitialized;
	bool teamsFlipped;
};

inline void ResetVersusScoreState(VersusScoreCache &cache) {
	cache.totalResult = 0;
	cache.halfInitialized = false;
	cache.teamsFlipped = false;
}

inline bool BeginVersusRecompute(VersusScoreCache &cache, bool teamsFlipped) {
	bool newHalf = !cache.halfInitialized || cache.teamsFlipped != teamsFlipped;
	if(newHalf) {
		cache.totalResult = 0;
	}

	cache.halfInitialized = true;
	cache.teamsFlipped = teamsFlipped;
	return newHalf;
}

inline int UpdateVersusScore(VersusScoreCache &cache, int newTotalResult) {
	if(newTotalResult <= cache.totalResult) {
		return cache.totalResult;
	}

	cache.totalResult = newTotalResult;
	return cache.totalResult;
}

}

#endif
