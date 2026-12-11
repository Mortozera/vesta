#pragma once
#include <imgui.h>
#include <vector>
#include <string>
#include <filesystem>
#include <limits>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <cmath>
namespace virtual_skin_studio {
struct Item {
    std::string model, finish, name;
    float wear;
    int pattern, counter;
    float rotation = 0.0f;
    int sticker = 0;
};
inline const char* profile_path(int profile) {
    static const char* paths[]={"PrismCS2_inventory.txt","PrismCS2_inventory_2.txt","PrismCS2_inventory_3.txt"};
    return paths[profile];
}
inline std::vector<Item> load(int profile=0) {
    std::vector<Item> items;
    std::ifstream in(profile_path(profile));
    if (!in && !std::filesystem::exists(profile_path(profile))) {
        static const char* legacy[] = {"aimnexus_virtual_inventory.txt", "aimnexus_virtual_inventory_2.txt",
                                       "aimnexus_virtual_inventory_3.txt"};
        in.open(legacy[profile]);
    }
    std::string line;
    while(items.size()<5000 && std::getline(in,line)) {
        std::istringstream row(line);
        Item item{};
        if(!(row >> std::quoted(item.model) >> std::quoted(item.finish)
                 >> std::quoted(item.name) >> item.wear >> item.pattern >> item.counter))
            continue;
        row >> std::ws;
        if(!row.eof() && (!(row >> item.rotation >> item.sticker)
                         || item.sticker < 0 || item.sticker > 3
                         || !std::isfinite(item.rotation)
                         || item.rotation < -180.0f || item.rotation > 180.0f))
            continue;
        items.push_back(item);
    }
    return items;
}
inline bool save(const std::vector<Item>& items, int profile) {
    const std::filesystem::path path = profile_path(profile);
    auto temporary = path;
    temporary += ".tmp";
    std::ofstream out(temporary, std::ios::trunc);
    out << std::setprecision(std::numeric_limits<float>::max_digits10);
    for(const auto& i:items)
        out << std::quoted(i.model) << ' ' << std::quoted(i.finish) << ' ' << std::quoted(i.name)
            << ' ' << i.wear << ' ' << i.pattern << ' ' << i.counter
            << ' ' << i.rotation << ' ' << i.sticker << '\n';
    out.close();
    std::error_code error;
    if(out) {
        std::filesystem::rename(temporary, path, error);
        if(!error) return true;
    }
    std::filesystem::remove(temporary, error);
    return false;
}
inline void draw(ImVec4 accent) {
    static const char* models[] = {"AK-47","AWP","M4A4","Glock-18","Desert Eagle","Faca","Luvas","Agente","M4A1-S","USP-S","P250","MP9","MAC-10","FAMAS","Galil AR","AUG","SG 553","SSG 08","P90","UMP-45","Nova","XM1014"};
    static const char* finishes[] = {"Carbono","Dourado","Metal escovado","Azul","Vermelho"};
    static int model=0, finish=0, pattern=0, counter=0;
    static float wear=0.1f;
    static char name[128]={}, search[128]={};
    static int profile=0;
    static std::vector<Item> items=load(profile);
    static bool saved=true;
    ImGui::TextColored(accent,"PrismCS2 | Skin Studio");
    ImGui::TextUnformatted("Inventario virtual local - demonstracao");
    const char* profiles[]={"Colecao principal","Terrorista (virtual)","Contra-Terrorista (virtual)"};
    int next_profile=profile;
    if(ImGui::Combo("Perfil local",&next_profile,profiles,IM_ARRAYSIZE(profiles))) {
        if(save(items,profile)) {
            profile=next_profile;
            items=load(profile);
            saved=true;
        } else saved=false;
    }
    ImGui::InputText("Pesquisar",search,sizeof(search));
    ImGui::Combo("Modelo",&model,models,IM_ARRAYSIZE(models));
    ImGui::Combo("Acabamento",&finish,finishes,IM_ARRAYSIZE(finishes));
    ImGui::SliderFloat("Desgaste",&wear,0.0f,1.0f);
    ImGui::SliderInt("Padrao",&pattern,0,1000);
    ImGui::SliderInt("Contador simulado",&counter,0,999999);
    ImGui::InputText("Nome personalizado",name,sizeof(name));
    static float rotation=0.0f;
    static int sticker=0;
    const char* stickers[]={"Nenhum","Estrela","Coroa","Diamante"};
    ImGui::Combo("Adesivo de demonstracao",&sticker,stickers,IM_ARRAYSIZE(stickers));
    ImGui::SliderFloat("Rotacao da amostra",&rotation,-180.0f,180.0f);
    ImGui::TextUnformatted("Amostra geometrica de material");
    const ImU32 colors[]={IM_COL32(48,52,58,255),IM_COL32(245,158,11,255),IM_COL32(175,185,195,255),IM_COL32(40,110,220,255),IM_COL32(190,45,55,255)};
    const ImVec2 p=ImGui::GetCursorScreenPos();
    const ImVec2 q={p.x+240.0f,p.y+76.0f};
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled(p,q,colors[finish],8.0f);
    d->PushClipRect(p,q,true);
    for(int n=0;n<24;++n) {
        const float x=p.x+float((n*37+pattern*13)%240);
        const float y=p.y+float((n*19+pattern*7)%76);
        d->AddLine({x,y},{x+12.0f,y+4.0f},IM_COL32(255,255,255,static_cast<int>(wear*150)),1.0f);
    }
    const float angle=rotation*0.01745329252f;
    const float cx=p.x+120.0f, cy=p.y+38.0f;
    const float w=45.0f*std::cos(angle);
    d->AddQuadFilled({cx-w,cy-20},{cx+w,cy-20},{cx+w+12,cy+20},{cx-w+12,cy+20},IM_COL32(25,25,30,210));
    if(sticker==1) d->AddText({cx-18,cy-8},IM_COL32(255,220,80,255),"STAR");
    if(sticker==2) d->AddText({cx-20,cy-8},IM_COL32(255,220,80,255),"CROWN");
    if(sticker==3) d->AddQuadFilled({cx,cy-12},{cx+12,cy},{cx,cy+12},{cx-12,cy},IM_COL32(130,220,255,255));
    d->PopClipRect();
    d->AddRect(p,q,ImGui::ColorConvertFloat4ToU32(accent),8.0f);
    ImGui::Dummy({240.0f,80.0f});
    if(ImGui::Button("Adicionar ao inventario virtual") && items.size()<5000) {
        items.push_back({models[model],finishes[finish],name,wear,pattern,counter,rotation,sticker});
        saved=save(items,profile);
    }
    ImGui::SameLine();
    if(ImGui::Button("Salvar")) saved=save(items,profile);
    ImGui::Text("Itens locais: %d",static_cast<int>(items.size()));
    if(!saved) ImGui::TextUnformatted("Erro ao salvar inventario local.");
    ImGui::Separator();
    ImGui::TextUnformatted("Inventario - editar itens");
    for(size_t i=0;i<items.size();) {
        const auto& item=items[i];
        std::string label=item.model+" | "+item.finish+" | "+item.name;
        if(search[0] && label.find(search)==std::string::npos){++i;continue;}
        ImGui::PushID(static_cast<int>(i));
        ImGui::TextUnformatted(label.c_str());
        ImGui::Text("Desgaste %.3f | Padrao %d | Contador %d",item.wear,item.pattern,item.counter);
        ImGui::Text("Adesivo: %s | Rotacao: %.0f graus",stickers[item.sticker],item.rotation);
        if(ImGui::Button("Carregar personalizacao")) {
            for(int j=0;j<IM_ARRAYSIZE(models);++j) if(item.model==models[j]) model=j;
            for(int j=0;j<IM_ARRAYSIZE(finishes);++j) if(item.finish==finishes[j]) finish=j;
            wear=item.wear; pattern=item.pattern; counter=item.counter;
            rotation=item.rotation;
            sticker=item.sticker;
            const auto count=item.name.copy(name,sizeof(name)-1);
            name[count]='\0';
        }
        ImGui::SameLine();
        if(ImGui::Button("Atualizar item")) {
            items[i]={models[model],finishes[finish],name,wear,pattern,counter,rotation,sticker};
            saved=save(items,profile);
        }
        ImGui::SameLine();
        bool remove=ImGui::Button("Remover");
        ImGui::PopID();
        if(remove) { items.erase(items.begin()+i); saved=save(items,profile); } else ++i;
    }
}
}
