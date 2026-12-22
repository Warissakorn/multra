#include "editor_interaction.hpp"
#include "row_table.hpp"
#include "table_grid.hpp"
#include "editor_window.hpp"
#include "demand_catalog_dialog.hpp"
#include "../commands/catalog_commands.hpp"
#include "../project/demand_catalog.hpp"
#include "../project/mode_codec.hpp"
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
namespace multra {
namespace {
template<class T> std::string nextCatalogId(const std::vector<T>& values,const std::string& prefix) {
    for(unsigned n=1;;++n){const auto id=prefix+std::to_string(n);
        if(std::none_of(values.begin(),values.end(),[&](const auto& v){return v.id==id;}))return id;}
}
}
void EditorWindow::editDemandCatalog() {
    DemandCatalog staged;
    try{
        const auto authored=history_.document().definition.value_or(AuthoringDefinition{});
        staged=resolveDemandCatalog(authored,data_);
        staged.modes=modesOf(resolveModes(authored,data_)); // owned by the copy only when a matrix names one (D269)
    }
    catch(const std::exception& e){showError(e);return;}
    const CatalogText tr=[this](const char* key){return text(key);};
    QDialog dialog(this);dialog.setObjectName("editorCatalogDialog");dialog.setWindowTitle(text("editorDemandCatalog"));
    auto* layout=new QVBoxLayout(&dialog);
    auto* help=new ReflowLabel(text("editorCatalogHelp"),&dialog);help->setWordWrap(true);layout->addWidget(help);
    auto* tabs=new QTabWidget(&dialog);layout->addWidget(tabs);
    auto* error=new ReflowLabel(&dialog);error->setObjectName("editorCatalogError");reserveMessageLines(error); // D708

    QTableWidget* typeTable=nullptr;QTableWidget* compositionTable=nullptr;
    const auto refresh=[&]{
        typeTable->setRowCount(0);compositionTable->setRowCount(0);
        const auto append=[](QTableWidget* table,const std::string& id,const std::string& name){
            const int at=table->rowCount();table->insertRow(at);
            table->setItem(at,0,new QTableWidgetItem(QString::fromStdString(id)));
            table->setItem(at,1,new QTableWidgetItem(QString::fromStdString(name)));
        };
        for(const auto& t:staged.vehicleTypes) {
            const auto at=staged.vehicleTypeNames.find(t.id);append(typeTable,t.id,at==staged.vehicleTypeNames.end()?std::string{}:at->second);
        }
        for(const auto& c:staged.compositions)append(compositionTable,c.id,c.name);
    };
    const auto typeEdit=[&](bool create){
        const int row=selectedRow(typeTable);if(!create && row<0)return;
        VehicleType value=create?(staged.vehicleTypes.empty()?VehicleType{}:*preferredVehicleType(staged.vehicleTypes)):staged.vehicleTypes[row];
        std::string name;
        if(!create)if(const auto at=staged.vehicleTypeNames.find(value.id);at!=staged.vehicleTypeNames.end())name=at->second;
        if(create)value.id=nextCatalogId(staged.vehicleTypes,"vehicle-type-");
        if(!editCatalogType(&dialog,value,name,staged.behaviours,tr))return;
        if(name.empty())staged.vehicleTypeNames.erase(value.id);else staged.vehicleTypeNames[value.id]=name;
        if(create)staged.vehicleTypes.push_back(value);else staged.vehicleTypes[row]=value;refresh();
    };
    const auto compositionEdit=[&](bool create){
        const int row=selectedRow(compositionTable);if(!create && row<0)return;
        Composition value=create?Composition{nextCatalogId(staged.compositions,"composition-"),{}}:staged.compositions[row];
        if(!editCatalogComposition(&dialog,value,staged.vehicleTypes,tr))return;
        if(create)staged.compositions.push_back(value);else staged.compositions[row]=value;refresh();
    };
    // Each of a table's selected rows, last first; a refusal leaves its row and the ones before it.
    const auto removeType=[&](int row){
        const auto id=staged.vehicleTypes[row].id;
        bool referenced=false;
        if(history_.document().definition)for(const auto& i:history_.document().definition->inputs)referenced|=i.vehicleTypeId==id;
        for(const auto& c:staged.compositions) {
            for(const auto& t:c.types)referenced|=t.vehicleTypeId==id;
            for(const auto& p:c.intervals)for(const auto& t:p.types)referenced|=t.vehicleTypeId==id;
        }
        if(history_.document().definition)for(const auto& x:history_.document().definition->routingDecisions)
            for(const auto& rule:x.typeRules)referenced|=rule.vehicleTypeId==id;
        if(referenced){error->setText(text("EDIT_REFERENCED_VEHICLE_TYPE"));return false;}
        staged.vehicleTypes.erase(staged.vehicleTypes.begin()+row);staged.vehicleTypeNames.erase(id);error->clear();return true;
    };
    const auto removeComposition=[&](int row){
        const auto id=staged.compositions[row].id;
        if(history_.document().definition)for(const auto& i:history_.document().definition->inputs)if(i.compositionId==id){
            error->setText(text("EDIT_REFERENCED_COMPOSITION"));return false;}
        staged.compositions.erase(staged.compositions.begin()+row);error->clear();return true;
    };
    const auto page=[&](QTableWidget*& table,const char* key,const char* object,const std::function<void(bool)>& edit,
                        const std::function<bool(int)>& remove){
        auto* body=new QWidget(tabs);auto* box=new QVBoxLayout(body);table=makeRowTable(body,object,2);
        table->setHorizontalHeaderLabels({text("editorColumnId"),text("editorColumnName")});
        box->addWidget(table);
        const auto removeRows=[&,table,remove]{
            const auto rows=selectedTableRows(table);
            for(auto row=rows.rbegin();row!=rows.rend();++row)if(!remove(*row))break;
            refresh();
        };
        std::vector<QAbstractButton*> made;
        for(const auto& pair:std::vector<std::pair<const char*,std::function<void()>>>{{"catalogAdd",[edit]{edit(true);}},
            {"catalogEdit",[edit]{edit(false);}},{"catalogDelete",removeRows}}){
            auto* button=new QPushButton(text(pair.first),body);button->setObjectName(QString(object)+pair.first);box->addWidget(button);
            connect(button,&QPushButton::clicked,&dialog,pair.second);made.push_back(button);
        }
        followRows(table,{made[1]},{made[2]});openRowOn(table,&dialog,[edit]{edit(false);});tabs->addTab(body,text(key));
    };
    page(typeTable,"editorCatalogType","editorCatalogTypes",typeEdit,removeType);
    page(compositionTable,"editorCatalogComposition","editorCatalogCompositions",compositionEdit,removeComposition);refresh();layout->addWidget(error);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{
        try{auto candidate=history_.document();putDemandCatalog(candidate,staged);validateDocument(candidate);dialog.accept();}
        catch(const ValidationError& e){const auto& issue=e.issues.front();error->setText(text(issue.code)+" · "+QString::fromStdString(issue.path));}
        catch(const std::exception& e){error->setText(text(e.what()));}
    });
    dialog.resize(640,520);if(dialog.exec()!=QDialog::Accepted)return;
    execute("editorDemandCatalog",[&](auto& document){putDemandCatalog(document,std::move(staged));});
}
}
