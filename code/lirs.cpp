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

//#include <bits/stdc++.h> 
#include <list>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <ctime>
#include "lirs.h"
#include <string.h>
using namespace std; 

LIRSCache::LIRSCache(int n) {
	csize = n;
	hits = 0;	// "hits" records the number of cache hit
	total_hits = 0;
	calls = 0;	// "calls" records the the number of total calls 
	total_calls = 0;
	migration = 0;	// "migration" records the number of data that is not cached in the optane while calling and need to be migrated into Optane then
	total_migration = 0;

	readHits = 0; 
	writeHits = 0; 
	evictedDirtyPage = 0; 

	if (n < 100) L_hirs = 1; // For cache size 1, behaves like LRU
	else L_hirs = 0.01*n;

	L_lirs = n - L_hirs;
	
	std::cout << "LIRS Algorithm is used" << std::endl;
	std::cout << "Cache size is: " << csize <<  std::endl;

}

LIRSCache::~LIRSCache() {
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
	accessType.clear(); 

	S.clear();
	S_ref.clear();
	Q.clear();
	Q_ref.clear();
}

void LIRSCache::refer(long long int x, string rwtype) {
	calls++;
	
	//accessType[x] = rwtype; 
	//total_calls++;
	// if reference is not cached

	// Special case: L_lirs == 0 (csize == 1), behave as LRU cache
	if (L_lirs == 0)	{
		if (!Q.empty() && Q.front() == x)	{
			hits++;
			if(rwtype == "Read"){
				readHits++;
			} else {
				writeHits++;
				accessType[x] = "Write";
			}
		}
		else	{
			if (!Q.empty())	{
				long long int Q_top = Q.front();
				if(accessType[Q_top] == "Write"){
					evictedDirtyPage++;
				}
				Q.erase(Q_ref[Q_top]);
				Q_ref.erase(Q_top);
				accessType.erase(Q_top);
			}
			Q.push_back(x);
			Q_ref[x] = std::prev(Q.end());
			accessType[x] = rwtype;
		}
		return;
	}

	// Case 0: size of S < L_lirs and x not in S
	if ((int)S.size() < L_lirs && S_ref.find(x) == S_ref.end())	{
		S.push_front(x);
		S_ref[x] = S.begin();
		IRR_labels[x] = "LIR";
		accessType[x] = rwtype; 
	}
	
	// Case 1: access LIR key
	else if (IRR_labels.find(x) != IRR_labels.end() && IRR_labels.find(x)->second == "LIR")	{
		hits++;
		if(rwtype == "Read"){
			readHits++;
			//total_hits++;
		} else {
			writeHits++;
			accessType[x] = "Write";
		}

		bool xAtBottom = x == S.back();
		S.erase(S_ref[x]);
		S.push_front(x);
		S_ref[x] = S.begin();

		if (xAtBottom)	{
			prune();
		}
	}

	// Case 2: Access resident HIR key
	else if (Q_ref.find(x) != Q_ref.end())	{
		hits++;
		if(rwtype == "Read"){
			readHits++;
			//total_hits++;
		} else {
			writeHits++;
			accessType[x] = "Write";
		}

		// Case 2a: resident HIR key in S
		if (S_ref.find(x) != S_ref.end())	{
			IRR_labels.find(x)->second = "LIR";
			S.erase(S_ref[x]);
			S.push_front(x);
			S_ref[x] = S.begin();
			Q.erase(Q_ref[x]);
			Q_ref.erase(x);

			long long int S_bottom = S.back();
			Q.push_back(S_bottom);
			Q_ref[S_bottom] = std::prev(Q.end());
			IRR_labels.find(S_bottom)->second = "HIR";
			S.erase(S_ref[S_bottom]);
			S_ref.erase(S_bottom);
			prune();
		}

		// Case 2b: resident HIR key not in S
		else	{
			Q.erase(Q_ref[x]);
			Q.push_back(x);
			Q_ref[x] = std::prev(Q.end());

			S.push_front(x);
			S_ref[x] = S.begin();
		}
	}

	// Case 3: Access non-resident key
	else 	{

		if ((int)Q.size() == L_hirs)	{
			long long int Q_top = Q.front();
			Q.erase(Q_ref[Q_top]);
			Q_ref.erase(Q_top);

			if(accessType[Q_top] == "Write"){
				evictedDirtyPage++;				
			}

			if (S_ref.find(Q_top) == S_ref.end())	{
				IRR_labels.erase(Q_top);
				accessType.erase(Q_top);
			}
		}
		accessType[x] = rwtype;
		
		// Case 3a: non-resident HIR key in S
		if (S_ref.find(x) != S_ref.end())	{
			IRR_labels.find(x)->second = "LIR";
			S.erase(S_ref[x]);
			S.push_front(x);
			S_ref[x] = S.begin();

			long long int S_bottom = S.back();
			Q.push_back(S_bottom);
			Q_ref[S_bottom] = std::prev(Q.end());
			IRR_labels.find(S_bottom)->second = "HIR";
			S.erase(S_ref[S_bottom]);
			S_ref.erase(S_bottom);
			prune();
		}

		// Case 3b: non-resident HIR key not in S
		else	{
			IRR_labels[x] = "HIR";
			S.push_front(x);
			S_ref[x] = S.begin();

			Q.push_back(x);
			Q_ref[x] = std::prev(Q.end());
		}
	}
}

void LIRSCache::prune()	{
	long long int S_bottom = S.back();
	while (!S.empty() && IRR_labels.find(S_bottom)->second == "HIR")	{
		S.erase(S_ref[S_bottom]);
		S_ref.erase(S_bottom);

		if (Q_ref.find(S_bottom) == Q_ref.end())	{
			IRR_labels.erase(S_bottom);
			accessType.erase(S_bottom);
		}

		if (!S.empty()) S_bottom = S.back();
	}
}

void LIRSCache::display() {
	// print the cached key after program terminate 
	for (std::list<long long int>::iterator xi = S.begin(); xi != S.end(); xi++) {
		std::cout << *xi << " ";
	}
	std::cout << std::endl;
}

void LIRSCache::cachehits() {
	// print the number of total cache calls, hits, and data migration size
	//std::cout << "LIRS Algorithm Summary " << std::endl;
	//std::cout << "the number of cache hits is: " << hits << std::endl;
	//std::cout << "the number of total calls is " << calls << std::endl;
    	//std::cout<<hits<<","<<calls<<","<<float(hits)/calls<< std::endl;
	//std::cout << "the data migration size into the optane is: " << ((double)migration) * 16 / 1024/ 1024 << "GB" << std::endl;
	std::cout<< "calls: " << calls << ", hits: " << hits << ", readHits: " << readHits << ", writeHits: " <<  writeHits << ", evictedDirtyPage: " << evictedDirtyPage << std::endl;


	std::ofstream result("ExperimentalResult.txt", std::ios_base::app);
	if (result.is_open()) { 
		result <<  "LIRS " << "CacheSize " << csize << " calls " << calls << " hits " << hits << " hitRatio " << float(hits)/calls << " readHits " << readHits << " readHitRatio " << float(readHits)/calls << " writeHits " << writeHits << " writeHitRatio " << float(writeHits)/calls << " evictedDirtyPage " << evictedDirtyPage << "\n" ;			
	}
	result.close();
}

void LIRSCache::refresh(){
	//when a new query is start, reset the "calls", "hits", and "migration" to zero
	calls = 0;
	hits = 0;
	migration = 0;
}

void LIRSCache::summary() {
	// print the number of total cache calls, hits, and data migration size
	std::cout << "the total number of cache hits is: " << total_hits << std::endl;
	std::cout << "the total number of total refered calls is " << total_calls << std::endl;
	std::cout << "the total data migration size into the optane is: " << ((double)total_migration) * 16 / 1024/ 1024 << "GB" << std::endl;

}

/*
complie the code in Ubuntu
g++ -std=c++11 lirs.cpp
*/
