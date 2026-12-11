// Pure life-allocation policy. Counts are personal extra respawns, not the
// initial deployment. A fixed zero is a real allocation, never an unset marker.
int LifeNextAllocation(bool opening,int initial,bool fixed,int fixedCount,int peak){return opening?initial:(fixed?fixedCount:peak);}
int LifeAccruedAllocation(int initial,int retryCount,int increment){return initial+retryCount*increment;}
int LifePeakAllocation(int peak,int allocated){return allocated>peak?allocated:peak;}
int LifeJoinRemaining(int budget,int maximumRemaining,bool otherHuman){if(!otherHuman)return budget;if(maximumRemaining<0)return 0;return maximumRemaining>budget?budget:maximumRemaining;}
int SquadBuddyAllowance(int desired,int humans){int free=4-humans;if(free<0)free=0;if(desired<0)desired=0;if(desired>2)desired=2;return desired<free?desired:free;}
