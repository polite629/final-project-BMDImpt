/****************************************************************************
  FileName     [ bmdMgr.cpp ]
  Synopsis     [ Define edge-weighted *BMD manager member functions ]
****************************************************************************/

#include <algorithm>
#include <cassert>
#include <cstdlib>
#include "bmdMgr.h"

static long long
absll(long long v)
{
   return (v < 0) ? -v : v;
}

static long long
gcdll(long long a, long long b)
{
   a = absll(a);
   b = absll(b);
   while (b != 0) {
      long long t = a % b;
      a = b;
      b = t;
   }
   return a;
}

void
BmdMgr::init(size_t nin, size_t h, size_t c)
{
   reset();
   _uniqueTable.init(h);
   _computedTable.init(c);
   BmdNode::setBmdMgr(this);

   _terminal = new BmdNodeInt(1);
   _terminal->incRefCount();

   _supports.reserve(nin + 1);
   _supports.push_back(constant(1));
   for (size_t i = 1; i <= nin; ++i)
      _supports.push_back(makeNode(i, constant(0), constant(1)));
}

void
BmdMgr::restart()
{
   size_t nin = _supports.size() - 1;
   size_t h = _uniqueTable.numBuckets();
   size_t c = _computedTable.size();
   init(nin, h, c);
}

void
BmdMgr::reset()
{
   _supports.clear();
   _computedTable.reset();

   vector<BmdNodeInt*> nodes;
   BmdHash::iterator bi = _uniqueTable.begin();
   for (; bi != _uniqueTable.end(); ++bi)
      nodes.push_back((*bi).second);
   sort(nodes.begin(), nodes.end(),
        [](const BmdNodeInt* a, const BmdNodeInt* b) {
           return a->_level > b->_level;
        });
   for (size_t i = 0; i < nodes.size(); ++i)
      delete nodes[i];
   _uniqueTable.reset();

   if (_terminal) {
      _terminal->decRefCount();
      delete _terminal;
      _terminal = 0;
   }
}

BmdNode
BmdMgr::constant(long long v)
{
   assert(_terminal != 0);
   return BmdNode(size_t(_terminal), v);
}

BmdNodeInt*
BmdMgr::uniquify(const BmdNode& base, const BmdNode& diff, unsigned level)
{
   BmdNodeInt* n = 0;
   BmdHashKey k(base(), base.weight(), diff(), diff.weight(), level);
   if (!_uniqueTable.check(k, n)) {
      n = new BmdNodeInt(base, diff, level);
      _uniqueTable.forceInsert(k, n);
   }
   return n;
}

BmdNode
BmdMgr::makeNode(unsigned level, const BmdNode& rawBase, const BmdNode& rawDiff)
{
   assert(level > 0);
   if (rawDiff == constant(0)) return rawBase;

   BmdNode base = rawBase;
   BmdNode diff = rawDiff;
   long long factor = gcdll(base.weight(), diff.weight());

   if (factor > 1) {
      base = BmdNode(base(), base.weight() / factor);
      diff = BmdNode(diff(), diff.weight() / factor);
   }
   else
      factor = 1;

   long long firstWeight = (base.weight() != 0) ? base.weight() : diff.weight();
   if (firstWeight < 0) {
      factor = -factor;
      base = BmdNode(base(), -base.weight());
      diff = BmdNode(diff(), -diff.weight());
   }

   BmdNodeInt* n = uniquify(base, diff, level);
   return BmdNode(size_t(n), factor);
}

BmdNode
BmdMgr::applyTerminal(BMD_APPLY_OP op, const BmdNode& f, const BmdNode& g)
{
   long long fv = f.getConstValue();
   long long gv = g.getConstValue();
   if (op == BMD_OP_ADD) return constant(fv + gv);
   if (op == BMD_OP_SUB) return constant(fv - gv);
   assert(op == BMD_OP_MUL);
   return constant(fv * gv);
}

BmdNode
BmdMgr::apply(BMD_APPLY_OP op, BmdNode f, BmdNode g)
{
   if (isCommutative(op) &&
       (g() < f() || (g() == f() && g.weight() < f.weight()))) {
      BmdNode tmp = f; f = g; g = tmp;
   }

   if (op == BMD_OP_ADD) {
      if (f == constant(0)) return g;
      if (g == constant(0)) return f;
   }
   else if (op == BMD_OP_SUB) {
      if (g == constant(0)) return f;
      if (f == g) return constant(0);
   }
   else if (op == BMD_OP_MUL) {
      if (f == constant(0) || g == constant(0)) return constant(0);
      if (f == constant(1)) return g;
      if (g == constant(1)) return f;
   }

   if (f.isTerminal() && g.isTerminal())
      return applyTerminal(op, f, g);

   BmdCacheKey k(f(), f.weight(), g(), g.weight(), op);
   BmdNode cached;
   if (_computedTable.read(k, cached)) return cached;

   unsigned v = f.getLevel();
   if (g.getLevel() > v) v = g.getLevel();

   BmdNode zero = constant(0);
   BmdNode f0 = (f.getLevel() == v) ? (f.getBase() * f.weight()) : f;
   BmdNode fd = (f.getLevel() == v) ? (f.getDiff() * f.weight()) : zero;
   BmdNode g0 = (g.getLevel() == v) ? (g.getBase() * g.weight()) : g;
   BmdNode gd = (g.getLevel() == v) ? (g.getDiff() * g.weight()) : zero;

   BmdNode r0;
   BmdNode rd;
   if (op == BMD_OP_ADD) {
      r0 = apply(BMD_OP_ADD, f0, g0);
      rd = apply(BMD_OP_ADD, fd, gd);
   }
   else if (op == BMD_OP_SUB) {
      r0 = apply(BMD_OP_SUB, f0, g0);
      rd = apply(BMD_OP_SUB, fd, gd);
   }
   else {
      r0 = apply(BMD_OP_MUL, f0, g0);
      rd = apply(BMD_OP_ADD,
                 apply(BMD_OP_ADD, apply(BMD_OP_MUL, f0, gd),
                                  apply(BMD_OP_MUL, fd, g0)),
                 apply(BMD_OP_MUL, fd, gd));
   }

   BmdNode ret = makeNode(v, r0, rd);
   _computedTable.write(k, ret);
   return ret;
}
