/****************************************************************************
  FileName     [ testBdd.cpp ]
  Synopsis     [ *BMD correctness tests and BDD vs. *BMD benchmarks ]
****************************************************************************/

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "bddMgr.h"
#include "bddNode.h"
#include "bmdMgr.h"
#include "bmdNode.h"

using namespace std;

static BddMgr* bm = 0;

struct BenchResult
{
   string name;
   unsigned width;
   size_t bddNodes;
   size_t bmdNodes;
   double bddMs;
   double bmdMs;
   size_t bddMem;
   size_t bmdMem;
};

static BddNode bddZero() { return BddNode::_zero; }

static vector<BddNode>
bddAdd(const vector<BddNode>& a, const vector<BddNode>& b)
{
   size_t n = (a.size() > b.size()) ? a.size() : b.size();
   vector<BddNode> sum;
   sum.reserve(n + 1);
   BddNode carry = bddZero();

   for (size_t i = 0; i < n; ++i) {
      BddNode ai = (i < a.size()) ? a[i] : bddZero();
      BddNode bi = (i < b.size()) ? b[i] : bddZero();
      sum.push_back(ai ^ bi ^ carry);
      carry = (ai & bi) | (ai & carry) | (bi & carry);
   }
   sum.push_back(carry);
   return sum;
}

static vector<BddNode>
bddMul(const vector<BddNode>& a, const vector<BddNode>& b)
{
   vector<BddNode> prod(1, bddZero());
   for (size_t i = 0; i < a.size(); ++i) {
      vector<BddNode> partial(i, bddZero());
      for (size_t j = 0; j < b.size(); ++j)
         partial.push_back(a[i] & b[j]);
      prod = bddAdd(prod, partial);
   }
   return prod;
}

static unsigned long long
evalBddWord(const vector<BddNode>& bits, const string& pattern)
{
   unsigned long long value = 0;
   for (size_t i = 0; i < bits.size(); ++i)
      if (bm->evalCube(bits[i], pattern) == 1)
         value |= (1ULL << i);
   return value;
}

static string
makePattern(unsigned width, unsigned long long a, unsigned long long b)
{
   string pattern(2 * width, '0');
   for (unsigned i = 0; i < width; ++i) {
      pattern[2 * i] = ((a >> i) & 1ULL) ? '1' : '0';
      pattern[2 * i + 1] = ((b >> i) & 1ULL) ? '1' : '0';
   }
   return pattern;
}

static vector<bool>
makeValues(unsigned width, unsigned long long a, unsigned long long b)
{
   vector<bool> values(2 * width, false);
   for (unsigned i = 0; i < width; ++i) {
      values[2 * i] = ((a >> i) & 1ULL) != 0;
      values[2 * i + 1] = ((b >> i) & 1ULL) != 0;
   }
   return values;
}

static BmdNode
bmdWord(BmdMgr& mgr, unsigned width, unsigned firstLevel)
{
   BmdNode word = mgr.constant(0);
   BmdNode weight = mgr.constant(1);
   for (unsigned i = 0; i < width; ++i) {
      word = word + (mgr.getSupport(firstLevel + 2 * i) * weight);
      weight = weight + weight;
   }
   return word;
}

static bool
checkOperation(const string& name, unsigned width, const vector<BddNode>& bddRoot,
               const BmdNode& bmdRoot)
{
   unsigned long long limit = 1ULL << width;
   for (unsigned long long a = 0; a < limit; ++a) {
      for (unsigned long long b = 0; b < limit; ++b) {
         string pattern = makePattern(width, a, b);
         vector<bool> values = makeValues(width, a, b);
         unsigned long long bddValue = evalBddWord(bddRoot, pattern);
         long long bmdValue = bmdRoot.eval(values);
         unsigned long long expect = 0;
         if (name == "add") expect = a + b;
         else if (name == "mul") expect = a * b;
         else if (name == "sub") expect = a - b;

         if (name == "sub") {
            long long signedExpect = static_cast<long long>(a) - static_cast<long long>(b);
            if (bmdValue != signedExpect) return false;
         }
         else if (bddValue != expect || bmdValue != static_cast<long long>(expect))
            return false;
      }
   }
   return true;
}

static BenchResult
runBench(const string& name, unsigned width)
{
   typedef chrono::high_resolution_clock Clock;
   BenchResult r;
   r.name = name;
   r.width = width;

   bm->init(2 * width, 32003, 64007);
   vector<BddNode> aBits, bBits;
   for (unsigned i = 0; i < width; ++i) {
      aBits.push_back(bm->getSupport(2 * i + 1));
      bBits.push_back(bm->getSupport(2 * i + 2));
   }

   Clock::time_point bddStart = Clock::now();
   vector<BddNode> bddRoot = (name == "mul") ? bddMul(aBits, bBits)
                                             : bddAdd(aBits, bBits);
   Clock::time_point bddEnd = Clock::now();

   BmdMgr bmdMgr(2 * width, 32003, 64007);
   BmdNode aWord = bmdWord(bmdMgr, width, 1);
   BmdNode bWord = bmdWord(bmdMgr, width, 2);

   Clock::time_point bmdStart = Clock::now();
   BmdNode bmdRoot = (name == "mul") ? (aWord * bWord) : (aWord + bWord);
   Clock::time_point bmdEnd = Clock::now();

   r.bddNodes = BddNode::countNodes(bddRoot);
   r.bmdNodes = bmdRoot.countNodes();
   r.bddMs = chrono::duration<double, milli>(bddEnd - bddStart).count();
   r.bmdMs = chrono::duration<double, milli>(bmdEnd - bmdStart).count();
   r.bddMem = r.bddNodes * sizeof(BddNodeInt);
   r.bmdMem = r.bmdNodes * sizeof(BmdNodeInt);
   return r;
}

static bool
runSelfTests()
{
   const unsigned width = 4;
   bm->init(2 * width, 32003, 64007);
   vector<BddNode> aBits, bBits;
   for (unsigned i = 0; i < width; ++i) {
      aBits.push_back(bm->getSupport(2 * i + 1));
      bBits.push_back(bm->getSupport(2 * i + 2));
   }

   BmdMgr bmdMgr(2 * width, 32003, 64007);
   BmdNode aWord = bmdWord(bmdMgr, width, 1);
   BmdNode bWord = bmdWord(bmdMgr, width, 2);

   bool addOk = checkOperation("add", width, bddAdd(aBits, bBits), aWord + bWord);
   bool mulOk = checkOperation("mul", width, bddMul(aBits, bBits), aWord * bWord);
   bool subOk = true;
   for (unsigned long long a = 0; a < (1ULL << width); ++a) {
      for (unsigned long long b = 0; b < (1ULL << width); ++b) {
         vector<bool> values = makeValues(width, a, b);
         if ((aWord - bWord).eval(values) !=
             static_cast<long long>(a) - static_cast<long long>(b))
            subOk = false;
      }
   }

   cout << "Self-test add: " << (addOk ? "PASS" : "FAIL") << endl;
   cout << "Self-test mul: " << (mulOk ? "PASS" : "FAIL") << endl;
   cout << "Self-test sub: " << (subOk ? "PASS" : "FAIL") << endl;
   return addOk && mulOk && subOk;
}

int
main()
{
   BddMgr manager;
   bm = &manager;
   bddMgr = &manager;

   if (!runSelfTests()) return 1;

   vector<unsigned> widths;
   widths.push_back(2);
   widths.push_back(4);
   widths.push_back(6);
   widths.push_back(8);
   widths.push_back(10);
   widths.push_back(12);

   cout << endl;
   cout << left << setw(8) << "op"
        << right << setw(8) << "width"
        << setw(12) << "bddNodes"
        << setw(12) << "bmdNodes"
        << setw(12) << "bddMs"
        << setw(12) << "bmdMs"
        << setw(12) << "bddMem"
        << setw(12) << "bmdMem" << endl;

   for (size_t i = 0; i < widths.size(); ++i) {
      BenchResult add = runBench("add", widths[i]);
      cout << left << setw(8) << add.name
           << right << setw(8) << add.width
           << setw(12) << add.bddNodes
           << setw(12) << add.bmdNodes
           << setw(12) << fixed << setprecision(3) << add.bddMs
           << setw(12) << fixed << setprecision(3) << add.bmdMs
           << setw(12) << add.bddMem
           << setw(12) << add.bmdMem << endl;

      BenchResult mul = runBench("mul", widths[i]);
      cout << left << setw(8) << mul.name
           << right << setw(8) << mul.width
           << setw(12) << mul.bddNodes
           << setw(12) << mul.bmdNodes
           << setw(12) << fixed << setprecision(3) << mul.bddMs
           << setw(12) << fixed << setprecision(3) << mul.bmdMs
           << setw(12) << mul.bddMem
           << setw(12) << mul.bmdMem << endl;
   }

   return 0;
}
