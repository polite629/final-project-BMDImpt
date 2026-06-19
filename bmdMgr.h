/****************************************************************************
  FileName     [ bmdMgr.h ]
  Synopsis     [ Define *BMD Manager ]
****************************************************************************/

#ifndef BMD_MGR_H
#define BMD_MGR_H

#include <map>
#include <vector>
#include "myHash.h"
#include "bmdNode.h"

using namespace std;

enum BMD_APPLY_OP
{
   BMD_OP_ADD = 1,
   BMD_OP_SUB = 2,
   BMD_OP_MUL = 3
};

class BmdHashKey
{
public:
   BmdHashKey(size_t b = 0, long long bw = 0, size_t d = 0,
              long long dw = 0, unsigned l = 0)
   : _b(b), _bw(bw), _d(d), _dw(dw), _l(l) {}

   size_t operator () () const {
      return ((_b >> 3) ^ (_d << 7) ^ (size_t(_bw) * 97) ^
              (size_t(_dw) * 193) ^ (size_t(_l) * 1315423911u));
   }

   bool operator == (const BmdHashKey& k) const {
      return _b == k._b && _bw == k._bw && _d == k._d &&
             _dw == k._dw && _l == k._l;
   }

private:
   size_t     _b;
   long long  _bw;
   size_t     _d;
   long long  _dw;
   unsigned   _l;
};

class BmdCacheKey
{
public:
   BmdCacheKey(size_t f = 0, long long fw = 0, size_t g = 0,
               long long gw = 0, unsigned op = 0)
   : _f(f), _fw(fw), _g(g), _gw(gw), _op(op) {}

   size_t operator () () const {
      return ((_f >> 4) ^ (_g << 5) ^ (size_t(_fw) * 389) ^
              (size_t(_gw) * 769) ^ (size_t(_op) * 2654435761u));
   }

   bool operator == (const BmdCacheKey& k) const {
      return _f == k._f && _fw == k._fw && _g == k._g &&
             _gw == k._gw && _op == k._op;
   }

private:
   size_t     _f;
   long long  _fw;
   size_t     _g;
   long long  _gw;
   unsigned   _op;
};

class BmdMgr
{
typedef Hash<BmdHashKey, BmdNodeInt*> BmdHash;
typedef Cache<BmdCacheKey, BmdNode>   BmdCache;

public:
   BmdMgr(size_t nin = 64, size_t h = 8009, size_t c = 30011)
   : _terminal(0) { init(nin, h, c); }
   ~BmdMgr() { reset(); }

   void init(size_t, size_t, size_t);
   void restart();

   BmdNode constant(long long);
   BmdNode makeNode(unsigned, const BmdNode&, const BmdNode&);
   BmdNode apply(BMD_APPLY_OP, BmdNode, BmdNode);

   const BmdNode& getSupport(size_t i) const { return _supports[i]; }
   size_t getNumSupports() const { return _supports.size(); }
   size_t uniqueNodeCount() const { return _uniqueTable.size(); }
   size_t terminalCount() const { return (_terminal == 0) ? 0 : 1; }

   BmdNodeInt* uniquify(const BmdNode&, const BmdNode&, unsigned);

private:
   vector<BmdNode>              _supports;
   BmdHash                     _uniqueTable;
   BmdCache                    _computedTable;
   BmdNodeInt*                _terminal;

   void reset();
   BmdNode applyTerminal(BMD_APPLY_OP, const BmdNode&, const BmdNode&);
   bool isCommutative(BMD_APPLY_OP op) const {
      return op == BMD_OP_ADD || op == BMD_OP_MUL;
   }
};

#endif // BMD_MGR_H
