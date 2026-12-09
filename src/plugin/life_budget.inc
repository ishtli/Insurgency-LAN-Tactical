// Pure life-allocation policy. Counts are personal extra respawns, not the
// initial deployment. A fixed zero is a real allocation, never an unset marker.
int LifeNextAllocation(bool opening,int initial,bool fixed,int fixedCount,int peak){return opening?initial:(fixed?fixedCount:peak);}
int LifeAccruedAllocation(int initial,int retryCount,int increment){return initial+retryCount*increment;}
int LifePeakAllocation(int peak,int allocated){return allocated>peak?allocated:peak;}
