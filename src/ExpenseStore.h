#pragma once
#include <algorithm>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct Expense { long long id; std::string title; std::string category; long long amountCents; std::string date; }; // date YYYY-MM-DD

/** Thread-safe in-memory expense store. Money is integer cents. Pure logic. */
class ExpenseStore {
  public:
    std::optional<Expense> create(std::string title,std::string category,long long cents,std::string date){
        if(!valid(title,category,cents,date)) return std::nullopt;
        std::lock_guard<std::mutex> lock(mu_);
        Expense e{nextId_++,std::move(title),std::move(category),cents,std::move(date)};
        items_.push_back(e); return e;
    }
    std::vector<Expense> list(const std::string& category,const std::string& month) const {
        std::lock_guard<std::mutex> lock(mu_); std::vector<Expense> out;
        for(auto& e:items_){
            if(!category.empty()&&e.category!=category) continue;
            if(!month.empty()&&e.date.rfind(month,0)!=0) continue;
            out.push_back(e);
        } return out;
    }
    std::optional<Expense> get(long long id) const {
        std::lock_guard<std::mutex> lock(mu_);
        for(auto& e:items_) if(e.id==id) return e;
        return std::nullopt;
    }
    bool erase(long long id){
        std::lock_guard<std::mutex> lock(mu_);
        auto it=std::remove_if(items_.begin(),items_.end(),[id](const Expense& e){return e.id==id;});
        if(it==items_.end()) return false; items_.erase(it,items_.end()); return true;
    }
    // month = YYYY-MM, empty = all time. Returns total cents + per-category cents.
    std::pair<long long,std::map<std::string,long long>> summary(const std::string& month) const {
        std::lock_guard<std::mutex> lock(mu_);
        long long total=0; std::map<std::string,long long> byCat;
        for(auto& e:items_){
            if(!month.empty()&&e.date.rfind(month,0)!=0) continue;
            total+=e.amountCents; byCat[e.category]+=e.amountCents;
        } return {total,byCat};
    }
    // Hydrate one persisted expense at startup (Postgres load); keeps its id.
    bool load(const Expense& e) {
        if (e.id <= 0 || !valid(e.title, e.category, e.amountCents, e.date)) return false;
        std::lock_guard<std::mutex> lock(mu_);
        for (const auto& item : items_)
            if (item.id == e.id) return false;
        items_.push_back(e);
        if (e.id >= nextId_) nextId_ = e.id + 1;
        return true;
    }
    static bool valid(const std::string& t,const std::string& c,long long cents,const std::string& d){
        return !t.empty()&&t.size()<=200&&!c.empty()&&c.size()<=50&&cents>0&&cents<=100000000000LL
            && d.size()==10 && d[4]=='-' && d[7]=='-';
    }
  private:
    mutable std::mutex mu_; std::vector<Expense> items_; long long nextId_=1;
};
