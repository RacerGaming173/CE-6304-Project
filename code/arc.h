/* 
We can use stl container list as a double
ended queue to store the cache keys, with
the descending time of reference from front
to back and a set container to check presence
of a key. But to fetch the address of the key
in the list using find(), it takes O(N) time.
This can be optimized by storing a reference
(iterator) to each key in a hash map. 
*/
#include <list>
#include <unordered_map>
#include <string.h>
using namespace std;
#ifndef _arc_H
#define _arc_H

class ARCCache
{
	std::list<long long int> T1, T2, B1, B2;

	std::unordered_map<long long int, std::list<long long int>::iterator> T1_ref;
	std::unordered_map<long long int, std::list<long long int>::iterator> T2_ref;
	std::unordered_map<long long int, std::list<long long int>::iterator> B1_ref;
	std::unordered_map<long long int, std::list<long long int>::iterator> B2_ref;

	int csize; // maximum capacity of cache
	int p; // target size of T1, between 0 and csize

	// record read-write type of resident pages
	std::unordered_map<long long int, string> accessType;

	// count cache hits
	long long int calls, total_calls;
	long long int hits, total_hits;

	long long int readHits;
	long long int writeHits;
	long long int evictedDirtyPage;

	long long int migration, total_migration;

	// move the LRU page of T1 or T2 into B1 or B2
	void replace(bool inB2);
	// drop a page from the cache and count it if it is dirty
	void evict(long long int);

public:
	ARCCache(int);
	~ARCCache();
	void refer(long long int, string);
	void display();

	// summary results
	void cachehits();

	void refresh();
	void summary();

};
#endif
