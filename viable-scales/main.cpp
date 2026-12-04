//
//  main.cpp
//  viable-scales
//
//  Created by jamesmcc on 8/7/14.
//  Copyright (c) 2014 jamesmcc. All rights reserved.
//

#include <vector>
#include <set>
#include <map>
#include <string>
#include <stdexcept>

class pchset
{
public:
	std::vector<int> p;
	
	pchset() {}
	pchset(int n) {
		p.resize(n);
	}
	
	pchset(int mask, int dummy)
	{
		p.reserve(__builtin_popcount(mask));
		for (int i = 0; i < 12; ++i) {
			if (mask & (1 << i)) {
				p.push_back(i);
			}
		}
	}
	
	pchset(std::vector<int> const& v_) : p(v_)
	{
	}
	
	pchset(const char* s)
	{
		int len = (int)strlen(s);
		p.resize(len);
		const char* pitchChars = "0123456789TE";
		for (int i = 0; i < len; ++i) {
			const char* whichPitch = strchr(pitchChars, s[i]);
			if (!whichPitch) throw std::runtime_error("bad pitch char");
			int pitch = (int)(whichPitch - pitchChars);
			p[i] = pitch;
		}
	}
	
	int size() const { return (int)p.size(); }
	
	bool operator< (const pchset& that) const
	{
		return weight() < that.weight();
	}
	
	bool operator> (const pchset& that) const
	{
		return weight() > that.weight();
	}
	
	bool operator==(const pchset& that) const
	{
		return weight() == that.weight();
	}
	
	int& operator[](size_t i) { return p[i]; }
	int  operator[](size_t i) const { return p[i]; }
	
	void rebase()
	{
		int off = p[0];
		for (int i = 0; i < size(); ++i) {
			p[i] -= off;
			while (p[i] < 0) p[i] += 12;
		}
	}
	
	void refit()
	{
		for (int i = 0; i < size(); ++i) {
			while (p[i] < 0) p[i] += 12;
			while (p[i] >= 12) p[i] -= 12;
		}
	}
	
	void monotonic()
	{
		int offset = 0;
		int prev = p[0];
		for (int i = 1; i < size(); ++i) {
			if (p[i] < prev) offset += 12;
			prev = p[i];
			p[i] += offset;
		}
	}
	
	
	
	pchset invert(bool doRebase = true) const
	{
		pchset tmp(size());
		for (int i = 0; i < size(); ++i) {
			tmp[i] = -p[size()-1-i];
		}
		if (doRebase) tmp.rebase();
		return tmp;
	}

	pchset xpose(int r, bool doRefit = true) const
	{
		pchset tmp(size());
		for (int i = 0; i < size(); ++i) {
			tmp[i] = p[i] + r;
		}
		if (doRefit) tmp.refit();
		return tmp;
	}
	
	pchset rot(int r, bool doRebase = true) const
	{
		pchset tmp(size());
		unsigned j = (unsigned)r % 12;
		for (int i = 0; i < size(); ++i) {
			int k = i + j;
			while (k >= size()) k -= size();
			//printf("r %d %d\n", i, k);
			tmp[i] = p[k];
		}
		//printf("rot %2d  : ", r); tmp.print(); printf("\n");
		if (doRebase) tmp.rebase();
		//printf("rot %2d  : ", r); tmp.print(); printf("\n");
		return tmp;
	}
	
	int64_t weight1() const
	{
		int64_t sum = size() << 12;
		for (int i = 0; i < size(); ++i) {
			sum += p[i]*p[i];
		}
		return sum;
	}
	
	int64_t weight() const
	{
		int64_t sum = (int64_t)size() << 12;
		for (int i = 0; i < size(); ++i) {
			sum += 1 << p[i];
		}
		return sum;
	}
	
	int64_t weight2() const
	{
		int64_t sum = (int64_t)size() << 48;
		for (int i = 0; i < size(); ++i) {
			sum += p[i] << 4*i;
		}
		return sum;
	}
	
	bool isSubsetOf(pchset const& b) const
	{
		for (int i = 0; i < size(); ++i) {
			int test = p[i];
			bool ok = false;
			for (int j = 0; j < b.size(); ++j) {
				if (test == b[j]) { ok = true; break; }
			}
			if (!ok) return false;
		}
		return true;
	}
	
	bool isAnySubsetOf(pchset const& b) const
	{
		for (int i = 0; i < 12; ++i) {
			pchset f = xpose(i);
			if (f.isSubsetOf(b)) return true;
		}
		return false;
	}
	
	bool isAnyInvSubsetOf(pchset const& b) const
	{
		pchset inv = invert();
		for (int i = 0; i < 12; ++i) {
			pchset f = xpose(i);
			if (f.isSubsetOf(b)) return true;
			f = inv.xpose(i);
			if (f.isSubsetOf(b)) return true;
		}
		return false;
	}
	
	bool isModeOf(pchset const& b) const
	{
		for (int i = 0; i < 12; ++i) {
			pchset f = xpose(i);
			if (*this == f) return true;
		}
		return false;
	}
	
	pchset minform() const
	{
		pchset minf = *this;
		int64_t minw = minf.weight();
		for (int i = 0; i < size(); ++i) {
			pchset f = rot(i);
			int64_t w = f.weight();
			if (w < minw) {
				minf = f;
				minw = w;
			}
		}
		return minf;
	}
	
	pchset minformv() const
	{
		return std::min(minform(), invert().minform());
	}
	bool minformIsInverse() const
	{
		return invert().minform() < minform();
	}
	
	std::vector<int> intervalVec() const
	{
		std::vector<int> tmp;
		tmp.resize(6);
		for (int i = 0; i < size()-1; ++i) {
			for (int j = i+1; j < size(); ++j) {
				int k = (p[j] - p[i]);
				if (k > 6) k = 12 - k;
				tmp[k-1]++;
			}
		}
		return tmp;
	}
	
	std::map<int, int> intervalMap() const
	{
		std::map<int, int> tmp;
		for (int i = 0; i < size()-1; ++i) {
			for (int j = i+1; j < size(); ++j) {
				int k = p[j] - p[i];
				tmp[k]++;
			}
		}
		return tmp;
	}
	
	std::vector<int> spacing() const
	{
		// expected to already be monotonic
		std::vector<int> tmp;
		for (int i = 1; i < size(); ++i) {
			tmp.push_back(p[i] - p[i-1]);
		}
		return tmp;
	}
	
	std::vector<pchset> permutations() const
	{
		std::vector<int> q = p;
		std::vector<pchset> out;
		do {
			pchset tmp(q);
			out.push_back(tmp);
		} while (std::next_permutation(q.begin(), q.end()));
		return out;
	}
	
	bool hasSpacing(int inInterval)
	{
		// expected to already be monotonic
		for (int i = 0; i < size()-1; ++i) {
			if (p[i+1] - p[i] == inInterval) return true;
		}
		return false;
	}

	bool spacingsAreAllLessThan(int inInterval) const
	{
		for (int i = 0; i < size()-1; ++i) {
			if (p[i+1]-p[i] >= inInterval) return false;
		}
		return true;
	}
	
	bool spacingsAreAllGreaterThan(int inInterval) const
	{
		for (int i = 0; i < size()-1; ++i) {
			if (p[i+1]-p[i] <= inInterval) return false;
		}
		return true;
	}
	
	int span() const
	{
		return p[size()-1] - p[0];
	}
	
	void print2() const {
		for (int i = 0; i < size(); ++i) printf("%2d ", p[i]);
	}
	
	void print(int pad = 0) const {
		const char* s = "0123456789TE";
		for (int i = 0; i < size(); ++i) printf("%c", s[p[i]]);
		if (pad) for (int i = size(); i < pad; ++i) printf(" ");
	}
	
	void printiv() const {
		int iv[6] = {0,0,0,0,0,0};
		for (int i = 1; i < size(); ++i) {
			for (int j = 0; j < i; ++j) {
				int k = p[i] - p[j];
				while (k < 0) k += 12;
				while (k >= 12) k -= 12;
				if (k >= 6) k = 12 - k;
				++iv[k-1];
			}
		}
		
		for (int i = 0; i < 6; ++i) printf("%1d", iv[i]);
	}
};

void addTriads(std::map<std::string, pchset>& s)
{
	s["dim"] = pchset({0,3,6});
	s["min"] = pchset({0,3,7});
	s["maj"] = pchset({0,4,7});
	s["aug"] = pchset({0,4,8});
	s["quartal"] = pchset({0,5,10});
}

void addIncompleteSeventhChords(std::map<std::string, pchset>& s)
{
	s["b9 trichord"]  = pchset({0,1,4});
	s["#9 trichord"]  = pchset({0,3,4});
	s["major trichord"]  = pchset({0,2,4});
	s["minor trichord"]  = pchset({0,2,3});
	s["phrygian trichord"]  = pchset({0,1,3});
	
	s["m137"]  = pchset({0,3,10});
	s["d137"]  = pchset({0,4,10});
	s["M137"]  = pchset({0,4,11});
	s["mM137"] = pchset({0,3,11});

	s["d157"]   = pchset({0,7,10});
	s["M157"]  = pchset({0,7,11});

	s["d37#9 d736"]   = pchset({0,6,11});
	s["d379 d73#5"]   = pchset({0,6,10});
}

void addSeventhChords(std::map<std::string, pchset>& s)
{
	s["dim7"]   = pchset({0,3,6,9});
	s["m7-5"]   = pchset({0,3,6,10});
	s["dimM7"]  = pchset({0,3,6,11});
	
	s["m7"]     = pchset({0,3,7,10});
	s["mM7"]    = pchset({0,3,7,11});
	
	s["7-5"]    = pchset({0,4,6,10});
	s["7"]      = pchset({0,4,7,10});
	s["7+5"]    = pchset({0,4,8,10});
	
	s["M7-5"]   = pchset({0,4,6,11});
	s["M7"]     = pchset({0,4,7,11});
	s["M7+5"]   = pchset({0,4,8,11});
	
	s["7sus4-5"] = pchset({0,5,6,10});
	s["7sus4"]   = pchset({0,5,7,10});
	s["M7sus4"]  = pchset({0,5,7,11});

	s["7sus2"]   = pchset({0,2,7,10});
	s["M7sus2"]  = pchset({0,2,7,11});

	s["M6"]     = pchset({0,4,7,9});
	s["m6"]     = pchset({0,3,7,9});
}

void addIncompleteNinthChords(std::map<std::string, pchset>& s)
{
	s["mM1379"]   = pchset({0,2,3,11});
//	s["m1379"]    = pchset({0,2,3,10});
//	s["M1379"]    = pchset({0,2,4,11});
//	s["d1379"]     = pchset({0,2,4,10});
	s["d137b9"]    = pchset({0,1,4,10});
	s["d137#9"]    = pchset({0,3,4,10});

	s["d157b9"]   = pchset({0,1,7,10});
	s["d1579"]    = pchset({0,2,7,10});
	s["M1579"]   = pchset({0,2,7,11});
	
	
	s["lydian tetrachord"]  = pchset({0,2,4,6});
	s["major tetrachord"]   = pchset({0,2,4,5});
	s["minor tetrachord"]   = pchset({0,2,3,5});
	s["phrygian tetrachord"]   = pchset({0,1,3,5});
}

void addAddedNoteTriads(std::map<std::string, pchset>& s)
{
	s["m add b9"]  = pchset({0,1,3,7});
	s["m add 9"]  = pchset({0,2,3,7});
	s["M add 9"]  = pchset({0,2,4,7});
	s["m add 11"] = pchset({0,3,5,7});
	s["M add 11"] = pchset({0,4,5,7});
}

void addScales(std::map<std::string, pchset>& s)
{
//	s["major pentatonic"]   = pchset({0,2,4,7,9});
//	s["dorian pentatonic"]   = pchset({0,2,3,7,9});
//	s["aeolian pentatonic"]  = pchset({0,2,3,7,8});
//	s["phrygian pentatonic"] = pchset({0,1,3,7,8});
//	s["locrian pentatonic"]  = pchset({0,1,3,6,8});

	s["major"]               = pchset({0,2,4,5,7,9,11});
	s["melodic minor"]       = pchset({0,2,3,5,7,9,11});
	s["harmonic minor"]      = pchset({0,2,3,5,7,8,11});
	s["harmonic phrygian"]   = pchset({0,1,3,5,7,8,11});
	s["harmonic major"]      = pchset({0,2,4,5,7,8,11});
	s["double harmonic"]     = pchset({0,1,4,5,7,8,11});
	s["harmonic lydian"]     = pchset({0,2,4,6,7,8,11});
	s["whole tone + 1"]      = pchset({0,2,4,6,7,8,10});
	
	s["purvi"]   = pchset({0,1,4,6,7,8,11});
	s["todi"]    = pchset({0,1,3,6,7,8,10});

	s["whole tone"]  = pchset({0,2,4,6,8,10});
	s["diminished"]  = pchset({0,1,3,4,6,7,9,10});
	s["augmented"]   = pchset({0,3,4,7,8,11});
	s["messiaen's mode 3"]  = pchset({0,1,2,4,5,6,8,9,10});
	s["messiaen's mode 4"]  = pchset({0,1,2,3,6,7,8,9});
	s["messiaen's mode 4B"] = pchset({0,1,3,6,7,9});
	s["messiaen's mode 4C"] = pchset({0,2,3,6,8,9});
	s["messiaen's mode 5"]  = pchset({0,1,2,6,7,8});
	s["messiaen's mode 6"]  = pchset({0,1,3,5,6,7,9,11});
	//s["messiaen's mode 7"] = pchset({0,1,2,3,4,6,7,8,9,10});
}

void addHeptatonicForteSets(std::map<std::string, pchset>& s)
{
	s["7-1" ]  = pchset("0123456").minform();
	s["7-2" ]  = pchset("0123457").minform();
	s["7-3" ]  = pchset("0123458").minform();
	s["7-4" ]  = pchset("0123467").minform();
	
	s["7-5" ]  = pchset("0123567").minform();
	s["7-6" ]  = pchset("0123478").minform();
	s["7-7" ]  = pchset("0123678").minform();
	s["7-8" ]  = pchset("0234568").minform();
	
	s["7-9" ]  = pchset("0123468").minform();
	s["7-10"]  = pchset("0123469").minform();
	s["7-11"]  = pchset("0134568").minform();
	s["7-Z12"]  = pchset("0123479").minform();
	
	s["7-13"]  = pchset("0124568").minform();
	s["7-14"]  = pchset("0123578").minform();
	s["7-15"]  = pchset("0124678").minform();
	s["7-16"]  = pchset("0123569").minform();
	
	s["7-Z17"]  = pchset("0124569").minform();
	s["7-Z18"]  = pchset("0123589").minform();
	s["7-19"]  = pchset("0123679").minform();
	s["7-20"]  = pchset("0124789").minform();
	
	s["7-21"]  = pchset("0124589").minform();
	s["7-22"]  = pchset("0125689").minform();
	s["7-23"]  = pchset("0234579").minform();
	s["7-24"]  = pchset("0123579").minform();
	
	s["7-25"]  = pchset("0234679").minform();
	s["7-26"]  = pchset("0134579").minform();
	s["7-27"]  = pchset("0124579").minform();
	s["7-28"]  = pchset("0135679").minform();
	
	s["7-29"]  = pchset("0124679").minform();
	s["7-30"]  = pchset("0124689").minform();
	s["7-31"]  = pchset("0134679").minform();
	s["7-32"]  = pchset("0134689").minform();
	
	s["7-33"]  = pchset("012468T").minform();
	s["7-34"]  = pchset("013468T").minform();
	s["7-35"]  = pchset("013568T").minform();
	s["7-Z36"]  = pchset("0123568").minform();
	
	s["7-Z37"]  = pchset("0134578").minform();
	s["7-Z38"]  = pchset("0124578").minform();
}

bool inRange(int x, int lo, int hi)
{
	return x >= lo && x <= hi;
}

bool isValidHeptatonic(pchset const& p)
{
	if (p.size() != 7) return false;
	if (p[0] != 0) return false;
	if (!inRange(p[1], 1, 3)) return false;
	if (!inRange(p[2], 3, 4)) return false;
	if (!inRange(p[3], 5, 6)) return false;
	if (!inRange(p[4], 6, 8)) return false;
	if (!inRange(p[5], 8, 9)) return false;
	if (!inRange(p[6], 10, 11)) return false;
	if (p[2] == 3 && p[4] == 8) return false;
	return true;
}

template <class A, class B>
std::map<B,A> map_inverse(std::map<A,B> const& in)
{
	// if the map is not bijective, there will be information lost.
	std::map<B,A> out;
	for (auto const& p : in) {
		out[p.second] = p.first;
	}
	return out;
}

template <class A, class B>
std::set<A> get_key_set(std::map<A,B> const& in)
{
	std::set<A> out;
	for (auto const& p : in) {
		out.insert(p.first);
	}
	return out;
}

template <class A, class B>
std::vector<A> get_key_vec(std::map<A,B> const& in)
{
	std::vector<A> out;
	for (auto const& p : in) {
		out.push_back(p.first);
	}
	return out;
}

template <class A, class B>
std::vector<B> get_value_vec(std::map<A,B> const& in)
{
	std::vector<B> out;
	for (auto const& p : in) {
		out.push_back(p.second);
	}
	return out;
}

template <class A, class B>
std::set<B> get_value_set(std::map<A,B> const& in)
{
	std::set<B> out;
	for (auto const& p : in) {
		out.insert(p.second);
	}
	return out;
}

std::set<pchset> makeAllScales()
{
	std::set<pchset> all;
	std::map<pchset, std::vector<pchset>> modes;
	std::vector<int> d;
	d.resize(7);
	
	d[0] = 0;
	for (d[1] = 1; d[1] <= 3; ++d[1]) {
	for (d[2] = std::max(3,d[1]+1); d[2] <= 4; ++d[2]) {
	for (d[3] = std::max(5,d[2]+1); d[3] <= 6; ++d[3]) {
	for (d[4] = std::max(6,d[3]+1); d[4] <= 8; ++d[4]) {
	if (d[2] == 3 && d[4] == 8) continue; // 1st inversion major triad rooted on the augmented 5th. throw it out.
	for (d[5] = std::max(8,d[4]+1); d[5] <= 9; ++d[5]) {
	for (d[6] = 10; d[6] <= 11; ++d[6]) {
		pchset p(d);
		all.insert(p);
	}}}}}}
	return all;
}

template <typename T>
std::set<pchset> findAllSupersets(pchset p, T const& c)
{
	std::set<pchset> s;
	for (pchset const& q : c) {
		if (p.isAnySubsetOf(q)) s.insert(q);
	}
	return s;
}

template <typename T>
bool findFirstSupersetOf(pchset p, T const& c, pchset& out)
{
	std::set<pchset> s;
	for (pchset const& q : c) {
		if (p.isAnySubsetOf(q)) {
			out = q;
			return true;
		}
	}
	return false;
}

template <typename T>
bool findFirstUntransposedSupersetOf(pchset p, T const& c, pchset& out)
{
	std::set<pchset> s;
	for (pchset const& q : c) {
		if (p.isSubsetOf(q)) {
			out = q;
			return true;
		}
	}
	return false;
}

template <typename T>
bool modeOf(pchset p, T const& c, pchset& out)
{
	std::set<pchset> s;
	for (pchset const& q : c) {
		if (p.isModeOf(q)) {
			out = q;
			return true;
		}
	}
	return false;
}

std::vector<int> monotonic(std::vector<int> const& in)
{
	std::vector<int> out;
	out.resize(in.size());
	int offset = 0;
	for (int i = 1; i < in.size(); ++i) {
		if (in[i] < in[i-1]) offset += 12;
		out[i] = in[i] + offset;
	}
	return out;
}

std::vector<int> rebase(std::vector<int> const& in)
{
	std::vector<int> out = in;
	int off = out[0];
	for (int i = 0; i < out.size(); ++i) {
		out[i] -= off;
		while (out[i] < 0) out[i] += 12;
	}
	return out;
}

int span(std::vector<int> const& in)
{
	return in[in.size()-1] - in[0];
}

void printVoicing(std::vector<int> const& in)
{
	const char* s = "0123456789TE";
	printf("%c", s[in[0]]);
	for (int i = 1; i < in.size(); ++i) {
		if (in[i] < in[i-1]) printf("|");
		else printf(" ");
		printf("%c", s[in[i]]);
	}
}

class pchsetLib
{
	std::map<std::string, pchset> mNameToPitchset;
	std::map<pchset, std::string> mPitchsetToName;
	std::map<pchset, pchset> mMinPitchsetMap;
	std::set<pchset> mPitchsets;
public:
	pchsetLib(std::map<std::string, pchset> const& inMap)
		: mNameToPitchset(inMap), mPitchsetToName(map_inverse(inMap)), mPitchsets(get_value_set(inMap))
	{
		for (auto const& p : mPitchsets) {
			mMinPitchsetMap[p.minform()] = p;
		}
	}
	
	std::set<pchset> const& all() const { return mPitchsets; }
	
	bool has(pchset const& p) const
	{
		return mPitchsets.find(p) != mPitchsets.end();
	}
	
	bool hasMinform(pchset const& p) const
	{
		return mMinPitchsetMap.find(p) != mMinPitchsetMap.end();
	}
	
	bool name(pchset const& p, std::string& out) const
	{
		auto i = mPitchsetToName.find(p);
		if (i ==  mPitchsetToName.end()) return false;
		out = i->second;
		return true;
	}
	
	bool fromName(std::string const& p, pchset& out) const
	{
		auto i = mNameToPitchset.find(p);
		if (i ==  mNameToPitchset.end()) return false;
		out = i->second;
		return true;
	}
	
	bool fromMinform(pchset const& p, pchset& out) const
	{
		auto i = mMinPitchsetMap.find(p);
		if (i ==  mMinPitchsetMap.end()) return false;
		out = i->second;
		return true;
	}
	
	bool findFirstSupersetOf(pchset const& p, pchset& out)
	{
		for (pchset const& q : mPitchsets) {
			if (p.isAnySubsetOf(q)) {
				out = q;
				return true;
			}
		}
		return false;
	}
	
	bool findFirstInvSupersetOf(pchset const& p, pchset& out)
	{
		for (pchset const& q : mPitchsets) {
			if (p.isAnyInvSubsetOf(q)) {
				out = q;
				return true;
			}
		}
		return false;
	}
	
	bool findFirstUntransposedSupersetOf(pchset const& p, pchset& out)
	{
		for (pchset const& q : mPitchsets) {
			if (q.isSubsetOf(p)) {
				out = q;
				return true;
			}
		}
		return false;
	}
	
	bool findLastUntransposedSupersetOf(pchset const& p, pchset& out)
	{
		bool found = false;
		for (pchset const& q : mPitchsets) {
			if (q.isSubsetOf(p)) {
				out = q;
				found = true;
			}
		}
		return found;
	}

	bool findNameOfFirstSupersetOf(pchset const& p, std::string& out)
	{
		pchset q;
		if (!findFirstSupersetOf(p, q)) return false;
		return name(q, out);
	}

	bool findNameOfFirstInvSupersetOf(pchset const& p, std::string& out)
	{
		pchset q;
		if (!findFirstInvSupersetOf(p, q)) return false;
		return name(q, out);
	}

	bool findNameOfFirstUntransposedSupersetOf(pchset const& p, std::string& out)
	{
		pchset q;
		if (!findFirstUntransposedSupersetOf(p, q)) return false;
		return name(q, out);
	}
	
	bool findNameOfLastUntransposedSupersetOf(pchset const& p, std::string& out)
	{
		pchset q;
		if (!findLastUntransposedSupersetOf(p, q)) return false;
		return name(q, out);
	}
	
	bool nameOfMinform(pchset const& p, std::string& out)
	{
		pchset m = p.minform();
		pchset q;
		if (!fromMinform(m,q)) return false;
		return name(q, out);
	}
};

struct ModeCollection
{
	pchset minform;
	std::vector<pchset> validModes;
	
	bool operator<(ModeCollection const& that) const
	{
		if (validModes.size() != that.validModes.size()) return validModes.size() < that.validModes.size();
		else return minform.weight() < that.minform.weight();
	}
	bool operator>(ModeCollection const& that) const
	{
		if (validModes.size() != that.validModes.size()) return validModes.size() > that.validModes.size();
		else return minform.weight() > that.minform.weight();
	}
};

std::string makeScaleName(pchset const& q)
{
	std::string s;
 
	// try to come up with names for unnamed modes
	bool isMinor = q[2] == 3;
	bool isPhrygian = isMinor && q[1] == 1;
	bool isMajor = q[2] == 4;
	bool isLydian = isMajor && q[3] == 6;
	bool isAugmented = isLydian && q[4] == 8;
	bool isDominant = isMajor && q[6] == 10;
	bool isMixolydian = isDominant && q[4] == 7;

	bool isHarmonic = q[5] == 8 && q[6] == 11;
	bool isMelodic = !isMajor && q[5] == 9 && q[6] == 11;
	
	bool isDorian = isMinor && !isMelodic && q[1] == 2 && q[5] == 9;
	bool isLocrian = isMinor && !isDorian && q[3] == 5 && q[4] == 6;
	
	if (isHarmonic) s += "harmonic ";
	else if (isMelodic) s += "melodic ";
	
	if (isAugmented) {
		s += "augmented ";
		if (isDominant) s += "dominant ";
		else s += "M7 ";
	} else if (isLydian) {
		s += "lydian ";
		if (isDominant) s += "dominant ";
	} else {
		if (isMixolydian) s += "mixolydian ";
		else if (isDominant) s += "dominant ";
		else if (isMajor) s += "major ";
		else if (isLocrian) s += "locrian ";
		else if (isPhrygian) s += "phrygian ";
		else if (isDorian) s += "dorian ";
		else if (isMinor) s += "minor ";
	}
	
	if (q[1] == 1 && !isPhrygian) s += "b9 ";
	if (q[1] == 3) s += "#9 ";
	if (q[1] == 2 && isLocrian) s += "M2 ";

	if (q[3] == 6 && !isLydian) s += "#11 ";
	
	if (q[4] == 6 && !isLocrian)   s += "b5 ";
	if (q[4] == 8 && !isAugmented) s += "#5 ";
	
	if (q[5] == 8 && !isMinor && !isHarmonic) s += "b13 ";
	if (q[5] == 9 && isMinor && !isDorian && !isMelodic) s += "M6 ";

	s.pop_back(); // drop trailing space

	return s;
}

void allPitchSets()
{

	std::map<std::string, pchset> b;
	addSeventhChords(b);
	addIncompleteNinthChords(b);
	addAddedNoteTriads(b);
	addTriads(b);
	addIncompleteSeventhChords(b);
	pchsetLib chords(b);

	std::map<std::string, pchset> c;
	addTriads(c);
	pchsetLib triads(c);

	std::map<pchset, std::set<pchset>> minmap;
	std::set<pchset> all;
	for (int i = 0; i < 2048; ++i) {
		int k = 2*i+1;
		all.insert(pchset(k, 0));
	}
	for (pchset const& p : all) {
		pchset m = p.minformv();
		minmap[m] = {};
	}
	for (pchset const& p : all) {
		pchset m = p.minformv();
		minmap[m].insert(p);
	}
	
	std::vector<int> bins;
	bins.resize(13);

	int i = 0;
	for (auto const& s : minmap) {
		int setsize = s.first.size();
		if (setsize < 3 || setsize > 4) continue;
		++bins[setsize];
		printf("%2d %2d   ", setsize, bins[setsize]);
		int j = 0;
		for (auto const& p : s.second) {
			if (p.minformIsInverse()) continue;
			//printf("     %2d ", j);
			p.print(setsize+2);
			//printf("\n");
			++j;
		}
		for (auto const& p : s.second) {
			if (p.minformIsInverse()) continue;
			//printf("     %2d ", j);
			p.print(setsize+2);
			//printf("\n");
			++j;
		}
		{
			std::string name = "";
			if (chords.nameOfMinform(s.first, name)) {
				printf(" %-20s ", name.c_str());
			}
		}
		printf("\n");
		
		j = 0;
		bool once = true;
		for (auto const& p : s.second) {
			if (!p.minformIsInverse()) continue;
			if (once) printf("%2d %2dB  ", setsize, bins[setsize]);
			once = false;
			//printf("     %2d ", j);
			p.print(setsize+2);
			//printf("\n");
			++j;
		}
		if (!once) {
			std::string name = "";
			if (chords.nameOfMinform(s.first.invert(), name)) {
				printf(" %-20s ", name.c_str());
			}
			printf("\n");
		}
		++i;
	}
}

bool same(std::vector<int> const& a, std::vector<int> const& b)
{
//	printf("same (");
//	printVoicing(a);
//	printf(" , ");
//	printVoicing(b);
//	printf(")\n");
	if (a.size() != b.size()) return false;
	for (int i = 0; i < (int)a.size(); ++i) {
//		printf("x %d %d %d\n", i, a[i], b[i]);
		if (a[i] != b[i]) return false;
	}
	return true;
}

void heptatonicScales()
{

printf(
"This is a chart of all 7 note pitch sets which have at least one mode which is a viable heptatonic scale.\n"
"\n"
"A viable heptatonic scale is one where:\n"
"\n"
"	There are 7 distinct pitches.\n"
"	The first, or root degree of the scale, is 0 semitones.\n"
"	The second degree is 1, 2 or 3 semitones (above root).\n"
"	The third degree is 3 or 4 semitones.\n"
"	The fourth degree is 5 or 6 semitones.\n"
"	The fifth degree is 6, 7 or 8 semitones.\n"
"	The sixth degree is 8 or 9 semitones.\n"
"	The seventh degree is 10 or 11 semitones.\n"
"	The first, third and fifth degree do not form a first inversion major triad, i.e. pitch set (0,3,8). Such a scale is considered mis-rooted.\n"
"\n"
"This definition is arbitrary, but it seems a useful one to me.\n"
"\n"
"The chart gives the Forte set number, the name of the scale, and a list of all its modes.\n"
"For each mode, the pitch set is given; an X indicates a nonviable mode; the root seventh chord is given; "
"an algorithm attempts to give a name for each viable mode.\n"
"\n"
);

	std::map<std::string, pchset> a;
	addScales(a);
	pchsetLib scales(a);

	std::map<std::string, pchset> b;
	addSeventhChords(b);
	pchsetLib seventhChords(b);

	std::map<std::string, pchset> c;
	addTriads(c);
	pchsetLib triads(c);

	std::map<std::string, pchset> d;
	addHeptatonicForteSets(d);
	pchsetLib heptatonicForteSets(d);
	
	std::set<pchset> allScales = makeAllScales();
	
	// change this to a set sorted by number of valid modes, then the minform weight.
	std::map<pchset, std::vector<pchset>, std::greater<pchset>> modes;
	
	for (auto const& p : allScales) {
		pchset m = p.minform();
		modes[m] = {};
	}
	for (auto const& p : allScales) {
		pchset m = p.minform();
		modes[m].push_back(p);
	}
	
	std::set<ModeCollection, std::greater<ModeCollection>> mcs;
	for (auto const& m : modes) {
		ModeCollection mc { m.first, m.second };
		mcs.insert(mc);
	}
	
	int i = 0;
    for (auto const& m : mcs) {
		std::string scaleName = "unnamed scale";
		pchset p = m.validModes[0];
		bool isUnnamed = !scales.fromMinform(m.minform, p);
		if (isUnnamed) {
			scaleName = makeScaleName(p);
		} else {
			scales.nameOfMinform(m.minform, scaleName);
		}
		
		std::string subsetName;
		if (isUnnamed && scales.findNameOfFirstSupersetOf(p, subsetName)) {
			subsetName = "a subset of " + subsetName;
		}
		
		std::string forteName = "";
		if (!heptatonicForteSets.findNameOfFirstSupersetOf(p, forteName)) {
			heptatonicForteSets.findNameOfFirstInvSupersetOf(p, forteName);
			forteName += "B";
		}
		
		printf("%2d   %-6s -- %s -- %s\n", i+1, forteName.c_str(), scaleName.c_str(), subsetName.c_str());
		for (int j = 0; j < 7; ++j) {
			pchset q = p.rot(j);
			printf("      %d  ", j+1);
			q.print();
			bool valid = isValidHeptatonic(q);
			printf(" %s ", valid ? " " : "X");

			pchset rootChord({q[0],q[2],q[4],q[6]});
			std::string rootChordName = "";
			seventhChords.findNameOfFirstUntransposedSupersetOf(rootChord, rootChordName);
			printf(" %-6s ", rootChordName.c_str());

			if (valid) {
				std::string modeName = makeScaleName(q);
				printf("   %s ", modeName.c_str());
			}

			printf("\n");
		}
		printf("\n");
		++i;
	}
	
    printf("\n--- James McCartney 2014\n\n");

}

int main(int argc, const char * argv[])
{
	heptatonicScales();
	return 0;
}
