#include <drogon/drogon.h>
#include "ExpenseStore.h"
#include "WebUi.h"
#include <iostream>
#include <memory>
#include "AuthConfig.h"
#include "DbConfig.h"
#ifdef WITH_POSTGRES
#include "PostgresStore.h"
#endif
using namespace drogon;
static ExpenseStore store;


static const authconfig::Config authConfig = authconfig::fromEnv();
#ifdef WITH_POSTGRES
static std::unique_ptr<ExpensePostgresStore> pg;
#endif

static bool authorized(const HttpRequestPtr& req) {
    return authconfig::authorized(authConfig, req->getHeader("x-api-key"),
                                  req->getHeader("authorization"));
}
static void persistUpsert(const Expense& item) {
#ifdef WITH_POSTGRES
    if (pg && !pg->upsert(item))
        std::cerr << "postgres upsert failed: " << pg->lastError() << "\n";
#else
    (void)item;
#endif
}
static void persistErase(long long id) {
#ifdef WITH_POSTGRES
    if (pg && !pg->erase(id))
        std::cerr << "postgres delete failed: " << pg->lastError() << "\n";
#else
    (void)id;
#endif
}
// Reads DATABASE_URL/PG* + APP_API_KEY state, hydrates the in-memory store
// from Postgres when enabled and reachable, and logs the active mode.
static void initStorage() {
    if (authConfig.enabled())
        std::cerr << "auth: APP_API_KEY set; mutating endpoints require X-Api-Key\n";
    const dbconfig::Config cfg = dbconfig::fromEnv();
    if (!cfg.enabled) {
        std::cerr << "storage: in-memory (default; build with -DWITH_POSTGRES=ON and "
                     "set DATABASE_URL or PG* for Postgres)\n";
        return;
    }
#ifdef WITH_POSTGRES
    pg = std::make_unique<ExpensePostgresStore>(cfg.connectionString);
    if (!pg->ok() || !pg->ensureSchema()) {
        std::cerr << "storage: Postgres unavailable (" << pg->lastError()
                  << "); continuing in-memory\n";
        pg.reset();
        return;
    }
    std::size_t loaded = 0;
    for (const auto& item : pg->loadAll())
        if (store.load(item)) ++loaded;
    std::cerr << "storage: Postgres via " << cfg.source << " (" << loaded
              << " expenses loaded)\n";
#else
    std::cerr << "storage: " << cfg.source
              << " set but built without -DWITH_POSTGRES=ON; using in-memory\n";
#endif
}
static Json::Value toJson(const Expense& e){Json::Value j;j["id"]=(Json::Int64)e.id;j["title"]=e.title;j["category"]=e.category;j["amountCents"]=(Json::Int64)e.amountCents;j["date"]=e.date;return j;}
static HttpResponsePtr jsonResp(const Json::Value& j,HttpStatusCode c=k200OK){auto r=HttpResponse::newHttpJsonResponse(j);r->setStatusCode(c);return r;}
static HttpResponsePtr err(const std::string& m,HttpStatusCode c){Json::Value j;j["error"]=m;return jsonResp(j,c);}
static HttpResponsePtr htmlResp() {
    auto resp = HttpResponse::newHttpResponse();
    resp->setContentTypeCode(CT_TEXT_HTML);
    resp->setBody(webui::indexHtml());
    return resp;
}
int main(int argc,char* argv[]){
 int port=argc>1?std::stoi(argv[1]):8091;
 initStorage();
 app().registerHandler("/",
        [](const HttpRequestPtr&, std::function<void(const HttpResponsePtr&)>&& cb) {
            cb(htmlResp());
        }, {Get});

    app().registerHandler("/healthz",[](const HttpRequestPtr&,std::function<void(const HttpResponsePtr&)>&& cb){Json::Value j;j["status"]="ok";cb(jsonResp(j));},{Get});
 app().registerHandler("/expenses",[](const HttpRequestPtr& req,std::function<void(const HttpResponsePtr&)>&& cb){
   if(req->method()==Post){if (!authorized(req)) return cb(err("unauthorized: valid X-Api-Key required", k401Unauthorized)); auto json=req->getJsonObject();
     if(!json||!(*json)["title"].isString()||!(*json)["category"].isString()||!(*json)["amountCents"].isIntegral()||!(*json)["date"].isString())
       return cb(err("title, category, amountCents (>0), date YYYY-MM-DD required",k400BadRequest));
     auto e=store.create((*json)["title"].asString(),(*json)["category"].asString(),(*json)["amountCents"].asInt64(),(*json)["date"].asString());
     if(!e) return cb(err("invalid expense fields",k400BadRequest));
     persistUpsert(*e);
     return cb(jsonResp(toJson(*e),k201Created));}
   Json::Value arr(Json::arrayValue);
   for(auto& e:store.list(req->getParameter("category"),req->getParameter("month"))) arr.append(toJson(e));
   cb(jsonResp(arr));
 },{Get,Post});
 app().registerHandler("/summary",[](const HttpRequestPtr& req,std::function<void(const HttpResponsePtr&)>&& cb){
   auto s=store.summary(req->getParameter("month"));
   Json::Value j;j["month"]=req->getParameter("month");j["totalCents"]=(Json::Int64)s.first;
   j["byCategory"]=Json::Value(Json::objectValue);
   for(auto& kv:s.second) j["byCategory"][kv.first]=(Json::Int64)kv.second;
   cb(jsonResp(j));
 },{Get});
 app().registerHandler("/expenses/{id}",[](const HttpRequestPtr& req,std::function<void(const HttpResponsePtr&)>&& cb,long long id){
   if(req->method()==Delete){if (!authorized(req)) return cb(err("unauthorized: valid X-Api-Key required", k401Unauthorized)); bool erased=store.erase(id); if(erased) persistErase(id); return cb(erased?jsonResp(Json::Value("deleted")):err("expense not found",k404NotFound));}
   auto e=store.get(id); cb(e?jsonResp(toJson(*e)):err("expense not found",k404NotFound));
 },{Get,Delete});
 app().addListener("127.0.0.1",port).setThreadNum(2).run(); return 0;
}
