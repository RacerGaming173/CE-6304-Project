/*
Adaptive Replacement Cache (ARC). See arc.h for the list names.
refer() follows the four cases of the ARC(c) pseudocode in
Megiddo and Modha, FAST 2003, Figure 4.
*/

//#include <bits/stdc++.h> 
#include <list>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <ctime>
#include "arc.h"
#include <string.h>
using namespace std;

ARCCache::ARCCache(int n) {
	csize = n;
	p = 0;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	readHits = 0;
	writeHits = 0;
	evictedDirtyPage = 0;

	std::cout << "ARC Algorithm is used" << std::endl;
	std::cout << "Cache size is: " << csize << std::endl;
}

ARCCache::~ARCCache() {
	csize = 0;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls 
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	readHits = 0; 
	writeHits = 0; 
	evictedDirtyPage = 0; 
	
	T1.clear(); T2.clear(); B1.clear(); B2.clear();
	T1_ref.clear(); T2_ref.clear(); B1_ref.clear(); B2_ref.clear();
	accessType.clear();
}

void ARCCache::evict(long long int x) {
	auto it = accessType.find(x);
	if (it != accessType.end()) {
		if (it->second == "Write") {
			evictedDirtyPage++;
		}
		accessType.erase(it);
	}
}

// REPLACE(x, p) in the paper. inB2 is true when the request x is in B2.
void ARCCache::replace(bool inB2) {
	int t1 = (int)T1.size();
	// The paper's invariants keep T2 non-empty when the T2 branch runs.
	// The T2.empty() check guards against calling back() on an empty list.
	if (t1 >= 1 && ((inB2 && t1 == p) || t1 > p || T2.empty())) {
		// move the LRU page of T1 to the MRU position of B1
		long long int old = T1.back();
		T1.pop_back();
		T1_ref.erase(old);
		evict(old);
		B1.push_front(old);
		B1_ref[old] = B1.begin();
	} else {
		// move the LRU page of T2 to the MRU position of B2
		long long int old = T2.back();
		T2.pop_back();
		T2_ref.erase(old);
		evict(old);
		B2.push_front(old);
		B2_ref[old] = B2.begin();
	}
}

void ARCCache::refer(long long int x, string rwtype) {
	calls++;

	auto t1 = T1_ref.find(x);
	auto t2 = T2_ref.find(x);

	// Case 1: x is in T1 or T2, a cache hit. Move x to the MRU position of T2.
	if (t1 != T1_ref.end() || t2 != T2_ref.end()) {
		hits++;
		if (t1 != T1_ref.end()) {
			T1.erase(t1->second);
			T1_ref.erase(t1);
		} else {
			T2.erase(t2->second);
			T2_ref.erase(t2);
		}
		T2.push_front(x);
		T2_ref[x] = T2.begin();

		if (rwtype == "Read") {
			readHits++;
		} else {
			writeHits++;
			accessType[x] = "Write";
		}
		return;
	}

	auto b1 = B1_ref.find(x);
	auto b2 = B2_ref.find(x);

	// Case 2: x is in B1, a miss. T1 was too small, so p grows.
	if (b1 != B1_ref.end()) {
		int delta = (B1.size() >= B2.size()) ? 1 : (int)(B2.size() / B1.size());
		p = std::min(p + delta, csize);
		replace(false);
		B1.erase(b1->second);
		B1_ref.erase(b1);
		T2.push_front(x);
		T2_ref[x] = T2.begin();
		accessType[x] = rwtype;
		return;
	}

	// Case 3: x is in B2, a miss. T2 was too small, so p shrinks.
	if (b2 != B2_ref.end()) {
		int delta = (B2.size() >= B1.size()) ? 1 : (int)(B1.size() / B2.size());
		p = std::max(p - delta, 0);
		replace(true);
		B2.erase(b2->second);
		B2_ref.erase(b2);
		T2.push_front(x);
		T2_ref[x] = T2.begin();
		accessType[x] = rwtype;
		return;
	}

	// Case 4: x is in none of the four lists, a miss.
	int L1 = (int)(T1.size() + B1.size());
	int total = (int)(T1.size() + T2.size() + B1.size() + B2.size());

	if (L1 == csize) {
		// Case A: L1 holds csize pages.
		if ((int)T1.size() < csize) {
			// delete the LRU key of B1, then free a cache slot
			long long int old = B1.back();
			B1.pop_back();
			B1_ref.erase(old);
			replace(false);
		} else {
			// B1 is empty. Delete the LRU page of T1 without keeping a ghost.
			long long int old = T1.back();
			T1.pop_back();
			T1_ref.erase(old);
			evict(old);
		}
	} else if (total >= csize) {
		// Case B: L1 holds fewer than csize pages and the directory has csize or more entries.
		if (total == 2 * csize) {
			// the directory is full, so delete the LRU key of B2
			long long int old = B2.back();
			B2.pop_back();
			B2_ref.erase(old);
		}
		replace(false);
	}

	// put x at the MRU position of T1
	T1.push_front(x);
	T1_ref[x] = T1.begin();
	accessType[x] = rwtype;
}

void ARCCache::display() {
	// print the resident keys, T1 first and then T2
	std::cout << "T1: ";
	for (std::list<long long int>::iterator xi = T1.begin(); xi != T1.end(); xi++) {
		std::cout << *xi << " ";
	}
	std::cout << std::endl << "T2: ";
	for (std::list<long long int>::iterator xi = T2.begin(); xi != T2.end(); xi++) {
		std::cout << *xi << " ";
	}
	std::cout << std::endl;
}

void ARCCache::cachehits() {
	std::cout << "calls: " << calls << ", hits: " << hits << ", readHits: " << readHits << ", writeHits: " << writeHits << ", evictedDirtyPage: " << evictedDirtyPage << ", p: " << p << std::endl;

	std::ofstream result("ExperimentalResult.txt", std::ios_base::app);
	if (result.is_open()) {
		result << "ARC " << "CacheSize " << csize << " calls " << calls << " hits " << hits << " hitRatio " << float(hits)/calls << " readHits " << readHits << " readHitRatio " << float(readHits)/calls << " writeHits " << writeHits << " writeHitRatio " << float(writeHits)/calls << " evictedDirtyPage " << evictedDirtyPage << "\n";
	}
	result.close();
}

void ARCCache::refresh() {
	// when a new query starts, reset "calls", "hits", and "migration" to zero
	calls = 0;
	hits = 0;
	migration = 0;
}

void ARCCache::summary() {
	std::cout << "the total number of cache hits is: " << total_hits << std::endl;
	std::cout << "the total number of total refered calls is " << total_calls << std::endl;
	std::cout << "the total data migration size into the optane is: " << ((double)total_migration) * 16 / 1024/ 1024 << "GB" << std::endl;
}
