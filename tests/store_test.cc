#include <cassert>
#include <iostream>
#include "../src/ExpenseStore.h"
int main(){
 ExpenseStore s;
 auto a=s.create("Groceries","food",125000,"2026-12-10");
 auto b=s.create("Metro card","travel",50000,"2026-12-11");
 auto c=s.create("Coffee","food",25000,"2026-11-30");
 assert(a&&b&&c);
 assert(!s.create("Bad","food",0,"2026-12-10"));       // amount must be > 0
 assert(!s.create("Bad","food",100,"10-12-2026"));     // date format
 assert(s.list("food","").size()==2);
 assert(s.list("","2026-12").size()==2);
 auto sum=s.summary("2026-12");
 assert(sum.first==175000 && sum.second["food"]==125000 && sum.second["travel"]==50000);
 assert(s.erase(b->id) && s.summary("2026-12").first==125000);
 std::cout<<"store_test passed\n"; return 0;
}
