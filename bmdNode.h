/****************************************************************************
  FileName     [ bmdNode.h ]
  Synopsis     [ Define basic *BMD node data structures ]
****************************************************************************/

#ifndef BMD_NODE_H
#define BMD_NODE_H

#include <cstddef>
#include <iostream>
#include <set>
#include <string>
#include <vector>

using namespace std;

class BmdMgr;
class BmdNodeInt;

class BmdNode
{
public:
   BmdNode() : _node(0), _weight(0) {}
   BmdNode(size_t n, long long w = 1);
   BmdNode(const BmdNode&);
   ~BmdNode();

   size_t operator () () const { return _node; }
   long long weight() const { return _weight; }
   BmdNode& operator = (const BmdNode&);
   bool operator == (const BmdNode& n) const {
      return _node == n._node && _weight == n._weight;
   }
   bool operator != (const BmdNode& n) const { return !(*this == n); }

   BmdNode operator + (const BmdNode&) const;
   BmdNode operator - (const BmdNode&) const;
   BmdNode operator * (const BmdNode&) const;
   BmdNode operator * (long long) const;
   BmdNode operator - () const;

   unsigned getLevel() const;
   bool isTerminal() const;
   long long getConstValue() const;
   const BmdNode& getBase() const;
   const BmdNode& getDiff() const;
   BmdNode getCofactor(unsigned, bool) const;
   long long eval(const vector<bool>&) const;
   size_t countNodes() const;
   string toString() const;

   static void setBmdMgr(BmdMgr* m) { _BmdMgr = m; }

private:
   size_t       _node;
   long long    _weight;
   static BmdMgr* _BmdMgr;

   BmdNodeInt* getBmdNodeInt() const { return reinterpret_cast<BmdNodeInt*>(_node); }
   void countNodesRecur(set<size_t>&) const;
};

ostream& operator << (ostream&, const BmdNode&);

class BmdNodeInt
{
   friend class BmdNode;
   friend class BmdMgr;

   BmdNodeInt(long long v)
   : _base(), _diff(), _value(v), _level(0), _refCount(0), _isTerminal(true) {}

   BmdNodeInt(const BmdNode& b, const BmdNode& d, unsigned l)
   : _base(b), _diff(d), _value(0), _level(l), _refCount(0), _isTerminal(false) {}

   void incRefCount() { ++_refCount; }
   void decRefCount() { if (_refCount > 0) --_refCount; }

   BmdNode     _base;       // f when x_level = 0
   BmdNode     _diff;       // positive Davio difference: f(1) - f(0)
   long long   _value;
   unsigned    _level;
   unsigned    _refCount;
   bool        _isTerminal;
};

#endif // BMD_NODE_H
