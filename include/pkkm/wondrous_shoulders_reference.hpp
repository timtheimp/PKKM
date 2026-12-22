#pragma once
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
namespace pkkm {
// Caller explicitly selects tier and d100. Read-only; no routing or mutation.
inline nlohmann::json wondrous_shoulders_reference(const std::string& tier, int roll) {
 if(roll<1||roll>100) throw std::invalid_argument("roll must be between 1 and 100");
 static const nlohmann::json tables=[] { const char* chunks[]={
#include "pkkm/wondrous_shoulders_data.inc"
 }; std::string s; for(const auto* c:chunks)s+=c; return nlohmann::json::parse(s); }();
 auto it=tables.find(tier); if(it==tables.end())throw std::invalid_argument("unsupported shoulders tier");
 auto result=it->at("metadata"); result["roll"]=roll;
 auto index=it->at("index").at(roll-1).get<int>();
 if(index<0){result["status"]="pending_source_gap";result["row"]=nullptr;}
 else {result["status"]="captured_row";result["row"]=it->at("rows").at(static_cast<std::size_t>(index));}
 return result;
}
}
