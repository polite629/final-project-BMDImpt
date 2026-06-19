bddMgr.o: bddMgr.cpp bddNode.h bddMgr.h myHash.h
bddNode.o: bddNode.cpp bddNode.h bddMgr.h myHash.h
bmdMgr.o: bmdMgr.cpp bmdMgr.h myHash.h bmdNode.h
bmdNode.o: bmdNode.cpp bmdMgr.h myHash.h bmdNode.h
myString.o: myString.cpp
testBdd.o: testBdd.cpp bddMgr.h myHash.h bddNode.h bmdMgr.h bmdNode.h
