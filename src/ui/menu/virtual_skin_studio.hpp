#pragma once
#include <imgui.h>
#include <vector>
#include <string>
#include <cstring>
#include <fstream>
#include <iomanip>
namespace virtual_skin_studio {
struct Item { std::string model, finish, name; float wear; int pattern, counter; };
inline std::vector<Item> load() {
    std::vector<Item> items;
    std::ifstream in("aimnexus_virtual_inventory.txt");
    Item item{};
    while(items.size()<5000 && in >> std::quoted(item.model) >> std::quoted(item.finish) >> std::quoted(item.name) >> item.wear >> item.pattern >> item.counter)
        items.push_back(item);
    return items;
}
inline bool save(const std::vector<Item>& items) {
    std::ofstream out("aimnexus_virtual_inventory.txt", std::ios::trunc);
    for(const auto& i:items)
        out << std::quoted(i.model) << ' ' << std::quoted(i.finish) << ' ' << std::quoted(i.name) << ' ' << i.wear << ' ' << i.pattern << ' ' << i.counter << '\n';
    out.flush();
    return static_cast<bool>(out);
}
inline void draw() {
    static const char* models[] = {"AK-47","AWP","M4A4","Glock-18","Desert Eagle","Faca","Luvas"};
    static const char* finishes[] = {"Carbono","Dourado","Metal escovado","Azul","Vermelho"};
    static int model=0, finish=0, pattern=0, counter=0;
    static float wear=0.1f;
    static char name[128]={}, search[128]={};
    static std::vector<Item> items=load();
    static bool saved=true;
    ImGui::TextColored(ImVec4(0.96f,0.62f,0.04f,1),"AIMNEXUS | Skin Studio");
    ImGui::TextUnformatted("Inventario virtual local - demonstracao");
    ImGui::InputText("Pesquisar",search,sizeof(search));
    ImGui::Combo("Modelo",&model,models,IM_ARRAYSIZE(models));
    ImGui::Combo("Acabamento",&finish,finishes,IM_ARRAYSIZE(finishes));
    ImGui::SliderFloat("Desgaste",&wear,0.0f,1.0f);
    ImGui::SliderInt("Padrao",&pattern,0,1000);
    ImGui::SliderInt("Contador simulado",&counter,0,999999);
    ImGui::InputText("Nome personalizado",name,sizeof(name));
    if(ImGui::Button("Adicionar ao inventario virtual") && items.size()<5000) {
        items.push_back({models[model],finishes[finish],name,wear,pattern,counter});
        saved=save(items);
    }
    ImGui::SameLine();
    if(ImGui::Button("Salvar")) saved=save(items);
    ImGui::Text("Itens locais: %d",static_cast<int>(items.size()));
    if(!saved) ImGui::TextUnformatted("Erro ao salvar inventario local.");
    ImGui::Separator();
    for(size_t i=0;i<items.size();) {
        const auto& item=items[i];
        std::string label=item.model+" | "+item.finish+" | "+item.name;
        if(search[0] && label.find(search)==std::string::npos){++i;continue;}
        ImGui::PushID(static_cast<int>(i));
        ImGui::TextUnformatted(label.c_str());
        ImGui::Text("Desgaste %.3f | Padrao %d | Contador %d",item.wear,item.pattern,item.counter);
        bool remove=ImGui::Button("Remover");
        ImGui::PopID();
        if(remove) { items.erase(items.begin()+i); saved=save(items); } else ++i;
    }
}
}
