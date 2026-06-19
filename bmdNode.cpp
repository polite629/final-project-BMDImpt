/****************************************************************************
  FileName     [ bmdNode.cpp ]
  Synopsis     [ Define edge-weighted *BMD node member functions ]
****************************************************************************/

#include <cassert>
#include <sstream>
#include "bmdMgr.h"
#include "bmdNode.h"

BmdMgr* BmdNode::_BmdMgr = 0;

BmdNode::BmdNode(size_t n, long long w) : _node(n), _weight(w)
{
   BmdNodeInt* ni = getBmdNodeInt();
   if (ni) ni->incRefCount();
}

BmdNode::BmdNode(const BmdNode& n) : _node(n._node), _weight(n._weight)
{
   BmdNodeInt* ni = getBmdNodeInt();
   if (ni) ni->incRefCount();
}

BmdNode::~BmdNode()
{
   BmdNodeInt* n = getBmdNodeInt();
   if (n) n->decRefCount();
}

BmdNode&
BmdNode::operator = (const BmdNode& n)
{
   if (_node == n._node && _weight == n._weight) return *this;
   BmdNodeInt* oldNode = getBmdNodeInt();
   if (oldNode) oldNode->decRefCount();
   _node = n._node;
   _weight = n._weight;
   BmdNodeInt* newNode = getBmdNodeInt();
   if (newNode) newNode->incRefCount();
   return *this;
}

BmdNode
BmdNode::operator + (const BmdNode& n) const
{
   return _BmdMgr->apply(BMD_OP_ADD, *this, n);
}

BmdNode
BmdNode::operator - (const BmdNode& n) const
{
   return _BmdMgr->apply(BMD_OP_SUB, *this, n);
}

BmdNode
BmdNode::operator * (const BmdNode& n) const
{
   return _BmdMgr->apply(BMD_OP_MUL, *this, n);
}

BmdNode
BmdNode::operator * (long long w) const
{
   return BmdNode(_node, _weight * w);
}

BmdNode
BmdNode::operator - () const
{
   return (*this) * -1;
}

unsigned
BmdNode::getLevel() const
{
   assert(getBmdNodeInt() != 0);
   return getBmdNodeInt()->_level;
}

bool
BmdNode::isTerminal() const
{
   assert(getBmdNodeInt() != 0);
   return getBmdNodeInt()->_isTerminal;
}

long long
BmdNode::getConstValue() const
{
   assert(isTerminal());
   return _weight * getBmdNodeInt()->_value;
}

const BmdNode&
BmdNode::getBase() const
{
   assert(!isTerminal());
   return getBmdNodeInt()->_base;
}

const BmdNode&
BmdNode::getDiff() const
{
   assert(!isTerminal());
   return getBmdNodeInt()->_diff;
}

BmdNode
BmdNode::getCofactor(unsigned level, bool phase) const
{
   assert(level > 0);
   if (isTerminal() || level > getLevel()) return *this;
   if (level == getLevel()) {
      BmdNode c = phase ? (getBase() + getDiff()) : getBase();
      return c * _weight;
   }

   BmdNode base = getBase().getCofactor(level, phase);
   BmdNode diff = getDiff().getCofactor(level, phase);
   return _BmdMgr->makeNode(getLevel(), base, diff) * _weight;
}

long long
BmdNode::eval(const vector<bool>& values) const
{
   if (isTerminal()) return getConstValue();
   unsigned level = getLevel();
   assert(level > 0 && level <= values.size());
   long long base = getBase().eval(values);
   if (!values[level - 1]) return _weight * base;
   return _weight * (base + getDiff().eval(values));
}

size_t
BmdNode::countNodes() const
{
   set<size_t> nodes;
   countNodesRecur(nodes);
   return nodes.size();
}

void
BmdNode::countNodesRecur(set<size_t>& nodes) const
{
   if (_node == 0 || isTerminal() || _weight == 0) return;
   if (!nodes.insert(_node).second) return;
   getBase().countNodesRecur(nodes);
   getDiff().countNodesRecur(nodes);
}

string
BmdNode::toString() const
{
   ostringstream os;
   if (isTerminal()) os << getConstValue();
   else os << _weight << "*BMD(level=" << getLevel()
           << ", base=" << getBase()()
           << "/" << getBase().weight()
           << ", diff=" << getDiff()()
           << "/" << getDiff().weight() << ")";
   return os.str();
}

ostream&
operator << (ostream& os, const BmdNode& n)
{
   return os << n.toString();
}
