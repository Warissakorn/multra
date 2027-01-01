#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/shell/editor_interaction.hpp"
#include "../src/editor/ui_design_tokens.hpp"
#include <QAbstractScrollArea>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>
#include <QStandardPaths>
#include <QTest>
#include <QTextBoundaryFinder>
#include <QToolButton>
#include <algorithm>
#include <filesystem>
#include <functional>
#include <iostream>
#include <vector>
using namespace multra;
// UI slice d1: the Properties dock's forms share one label column, wrap at narrow width, and keep
// their commit boundaries. Presentation only: nothing here may change when an edit commits.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class T> T* item(QObject& root,const char* name){auto* value=root.findChild<T*>(name);require(value,"Missing Properties widget");return value;}
void settle(){QApplication::processEvents();QTest::qWait(20);}
struct Pair {QWidget* label;QWidget* field;};
std::vector<Pair> pairs(QFormLayout* form) {
    std::vector<Pair> out;
    for(int row=0;row<form->rowCount();++row) {
        auto* l=form->itemAt(row,QFormLayout::LabelRole);auto* f=form->itemAt(row,QFormLayout::FieldRole);
        if(!l||!f||!l->widget()||!f->widget())continue;
        if(!dynamic_cast<ReflowLabel*>(l->widget())||!l->widget()->isVisibleTo(form->parentWidget()))continue;
        out.push_back({l->widget(),f->widget()});
    }
    return out;
}
QScrollArea* page(EditorWindow& window){return item<QScrollArea>(window,"editorPropertiesScroll");}
// The forms on show, each with a labelled field.
std::vector<QFormLayout*> forms(QWidget* body) {
    std::vector<QFormLayout*> out;
    for(auto* form:body->findChildren<QFormLayout*>())if(form->parentWidget()->isVisible()&&!pairs(form).empty())out.push_back(form);
    return out;
}
const char* const sections[]={"editorLanesSection","editorLinkTypeSection","editorBehaviourSection","editorGeometryHeading","editorSplitHeading","editorAppearance",
    "editorAttachmentsHeading","editorShapeHeading","editorBackground"};
void openAll(EditorWindow& window,bool open=true){for(const auto* key:sections)item<QAction>(window,key)->setChecked(open);settle();}
// D863: each thing Properties can be about, one after the other; it ends on the Link.
void eachSubject(EditorWindow& window,const std::function<void(const char*)>& look) {
    const auto& n=window.history().document().network;
    const auto link=n.links.front().id,connector=n.connectors.front().id;
    for(const auto& [name,id]:{std::pair{"nothing",std::string{}},{"Connector",connector},{"Link",link}}){window.canvas()->select(id);settle();look(name);}
}
// Every label/field pair laid out on one row starts its field at one x, whatever is selected.
void aligned(EditorWindow& window,const char* where,bool beside=true) {
    auto* body=page(window)->widget();int x=-1,rows=0;
    eachSubject(window,[&](const char* subject){
        for(auto* form:forms(body))for(const auto& p:pairs(form)) {
            if(!p.label->isVisible())continue;
            if(p.label->height()<p.label->heightForWidth(p.label->width())) {
                std::cerr<<where<<", "<<subject<<": "<<p.field->objectName().toStdString()<<" label "<<p.label->width()<<'x'<<p.label->height()<<", needs "<<p.label->heightForWidth(p.label->width())<<'\n';
                require(false,"A Properties label is clipped");
            }
            const auto label=QRect(p.label->mapTo(body,QPoint()),p.label->size());
            const auto field=QRect(p.field->mapTo(body,QPoint()),p.field->size());
            if(field.top()>=label.bottom())continue; // wrapped below its label
            ++rows;
            if(!beside)std::cerr<<where<<", "<<subject<<": "<<p.field->objectName().toStdString()<<" beside its label; host "<<form->parentWidget()->width()
                <<", policy "<<form->rowWrapPolicy()<<", viewport "<<page(window)->viewport()->width()<<'\n';
            require(field.width()>=80,"A field beside its label is squeezed");
            if(x<0)x=field.left();
            else if(std::abs(field.left()-x)>1){std::cerr<<where<<", "<<subject<<": "<<p.field->objectName().toStdString()<<" at "<<field.left()<<", column at "<<x<<'\n';require(false,"Properties fields do not share one column");}
        }
    });
    require(beside?rows>0:rows==0,beside?"No Properties row sits beside its label":"A narrow form kept a field beside its label");
}
int rowOf(QFormLayout* form,QWidget* field){int row=-1;QFormLayout::ItemRole role;form->getWidgetPosition(field,&row,&role);return row;}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>=2,"Expected data directory");const std::filesystem::path data(argv[1]);
        EditorWindow window(data);window.resize(1360,860);window.show();settle();
        window.openFile(QString::fromStdString((data/"scenarios/crossing.json").string()));settle();
        auto* canvas=window.canvas();auto* language=item<QComboBox>(window,"editorLanguage");
        auto* dock=item<QDockWidget>(window,"editorInspectorDock");
        canvas->select(window.history().document().network.links.front().id);settle();
        openAll(window);
        if(argc>2) { // before/after evidence, taken before any assertion
            const QString prefix=QString::fromUtf8(argv[2]);
            require(dock->grab().save(prefix+"-en-1360.png"),"Screenshot failed");
            language->setCurrentIndex(1);window.resize(1024,768);settle();
            require(dock->grab().save(prefix+"-th-1024.png"),"Screenshot failed");
            dock->setFloating(true);dock->resize(200,700);settle();
            require(dock->grab().save(prefix+"-th-narrow.png"),"Screenshot failed");
            dock->setFloating(false);language->setCurrentIndex(0);window.resize(1360,860);settle();
        }
        // The long markings label wraps in the column instead of pushing every Link field down.
        auto* markings=item<QLineEdit>(window,"editorLinkMarkings");
        auto* linkForm=qobject_cast<QFormLayout*>(markings->parentWidget()->layout());require(linkForm,"Link form missing");
        require(markings->y()<linkForm->labelForField(markings)->geometry().bottom(),"Markings field wrapped below its label at 1360");
        auto* fold=item<QAction>(window,"editorSplitHeading");
        for(const auto& size:{QSize(1360,860),QSize(1024,768)})for(int lang:{0,1}) {
            openAll(window,size.width()!=1024||lang==0);
            language->setCurrentIndex(lang);window.resize(size);settle();
            aligned(window,lang?"th":"en");
        }
        // D205: a label with no break point (Thai on Windows, where Qt has no libthai, measured 123 px)
        // cannot wrap. A little wider than the column, its row stays beside it, and the column it widens
        // is every form's, not only its own. The forcing first: the word is just wider than the column.
        openAll(window);language->setCurrentIndex(0);window.resize(1360,860);settle();
        auto* gapLabel=qobject_cast<QLabel*>(qobject_cast<QFormLayout*>(item<QWidget>(window,"editorMedianGap")->parentWidget()->layout())
                                             ->labelForField(item<QWidget>(window,"editorMedianGap")));
        require(gapLabel,"Median gap label missing");
        // Windows' word was 3 px over; a narrow letter reaches that without overshooting into a wrap.
        for(int n=1;gapLabel->QLabel::minimumSizeHint().width()<editorDesign::formLabelWidth+3;++n){gapLabel->setText(QString(n,QChar('i')));settle();}
        const int word=gapLabel->QLabel::minimumSizeHint().width();
        require(word>editorDesign::formLabelWidth+1&&word<editorDesign::formLabelWidth*5/4,"Setup: the unbreakable label is not just wider than the column");
        require(gapLabel->width()>=word,"Setup: the unbreakable label's row wrapped instead of widening");
        aligned(window,"unbreakable");
        // The column narrows back while a section is folded (Windows: Thai at 1360, then English at 1024): a
        // hidden form must not keep the old column. The forcing first: it is hidden.
        fold->trigger();settle();
        require(!item<QWidget>(window,"editorMedianGap")->isVisible(),"Setup: the section is still open");
        language->setCurrentIndex(1);settle();language->setCurrentIndex(0);settle(); // the table restores the text
        require(gapLabel->QLabel::minimumSizeHint().width()<=editorDesign::formLabelWidth,"Setup: the label text was not restored");
        aligned(window,"hidden fold");
        fold->trigger();settle();
        aligned(window,"restored");
        // Narrow floating panel: fields drop below their labels, nothing clips or scrolls sideways.
        dock->setFloating(true);dock->resize(200,700);settle();
        require(dock->width()<=220,"Narrow fixture did not take effect");
        for(int lang:{0,1}) {
            language->setCurrentIndex(lang);settle();
            // D245: Qt finds Thai line breaks through libthai. Without it (Windows CI before D245) a Thai sentence
            // breaks only at its spaces: the effective-behaviour text asked 257 px and held the panel at 273 px.
            if(lang==1) {
                QTextBoundaryFinder breaks(QTextBoundaryFinder::Line,QString::fromUtf8("คลังพฤติกรรมแก้ไขแคตตาล็อกของโปรเจกต์เอง"));
                int inner=0;while(breaks.toNextBoundary()>0&&breaks.position()<breaks.string().size())++inner;
                require(inner>0,"Qt has no Thai line breaking here (libthai not found, or LIBTHAI_DICTDIR wrong)");
            }
            // D244: a wrapped text asks only for its longest word; on Windows the effective-behaviour
            // text asked 257 px and held the panel at 273 px, so the top forms kept two columns.
            for(auto* text:dock->widget()->findChildren<QLabel*>())
                if(text->isVisible()&&text->wordWrap()&&!text->text().isEmpty()&&!text->property("editorFormLabel").toBool()) {
                    int word=0;for(const auto& part:text->text().split(QRegularExpression("\\s+"),Qt::SkipEmptyParts))word=std::max(word,text->fontMetrics().horizontalAdvance(part));
                    if(text->minimumSizeHint().width()>word+8) {
                        std::cerr<<text->objectName().toStdString()<<": minimum "<<text->minimumSizeHint().width()<<", QLabel "<<text->QLabel::minimumSizeHint().width()
                                 <<", set "<<text->minimumWidth()<<", longest word "<<word<<'\n';
                        require(false,"A wrapped Properties text asks for more than its longest word");
                    }
                }
            aligned(window,"narrow",false);
            // Labels, fields and headings fit; only text-only action buttons, which cannot wrap, may need the
            // page's horizontal scroll (they did before D195 too; OWNER_SITTING E17).
            eachSubject(window,[&](const char*){
                auto* scroll=page(window);
                for(auto* w:scroll->widget()->findChildren<QWidget*>())
                    if(w->isVisible()&&qobject_cast<QFormLayout*>(w->parentWidget()->layout())&&!qobject_cast<QToolButton*>(w)&&w->minimumSizeHint().width()>scroll->viewport()->width()) {
                        std::cerr<<w->objectName().toStdString()<<": "<<w->minimumSizeHint().width()<<" of "<<scroll->viewport()->width()<<'\n';
                        require(false,"A narrow Properties label or field is wider than its page");
                    }
            });
        }
        // D242: on Windows a page's widest action button made the Link page wide enough for two columns
        // (Linux: 248 px, 8 px short of it), so its form kept rows beside their labels in a 188 px viewport.
        // The forcing first: a longer button text makes the page that wide.
        {
            language->setCurrentIndex(0);settle();
            auto* addPoint=item<QAction>(window,"editorAddLinkPoint");
            auto* page=::page(window);const auto margins=linkForm->contentsMargins();
            const int twoColumns=2*editorDesign::formLabelWidth+margins.left()+margins.right();
            for(int n=1;page->widget()->minimumSizeHint().width()<twoColumns+40;++n){addPoint->setText(QString(n,QChar('M')));settle();}
            // Only the viewport narrows: from about 290 px, two columns' worth, to 188, with the page at its minimum.
            dock->resize(300,700);settle();const int before=page->widget()->width();
            require(page->viewport()->width()>=twoColumns&&before>page->viewport()->width(),"Setup: the wide viewport does not show two columns");
            require(linkForm->rowWrapPolicy()==QFormLayout::WrapLongRows,"A viewport wide enough for two columns kept the Link form stacked");
            dock->resize(200,700);settle();
            require(page->widget()->width()==before&&page->widget()->width()>page->viewport()->width(),"Setup: the Link page is not wider than its viewport");
            aligned(window,"wide page",false);
            language->setCurrentIndex(1);settle();language->setCurrentIndex(0);settle(); // the table restores the text
            require(page->widget()->minimumSizeHint().width()<twoColumns,"Setup: the button text was not restored");
        }
        // D243/D863: a heading's text cannot wrap. Longer than the panel, it elides instead of holding the panel wide.
        {
            language->setCurrentIndex(0);settle();
            auto* toggle=item<QToolButton>(window,"editorAppearanceToggle");auto* appearance=item<QAction>(window,"editorAppearance");
            for(int n=1;toggle->sizeHint().width()<2*editorDesign::formLabelWidth+40;++n)appearance->setText(QString(n,QChar('M')));
            settle();dock->resize(200,700);settle();
            require(dock->width()<=220,"A long heading widened the narrow panel");
            require(toggle->isVisible()&&toggle->width()<toggle->sizeHint().width(),"The long heading did not shrink to the panel");
            aligned(window,"long heading",false);
            language->setCurrentIndex(1);settle();language->setCurrentIndex(0);settle(); // the table restores the text
            require(toggle->sizeHint().width()<2*editorDesign::formLabelWidth,"Setup: the heading's text was not restored");
        }
        dock->setFloating(false);language->setCurrentIndex(0);window.resize(1360,860);settle();
        // Immediate settings and Apply sections stay apart, divided, and keep their commit triggers.
        auto* side=item<QComboBox>(window,"editorDrivingSide");auto* level=item<QComboBox>(window,"editorObjectLevel");
        auto* divider=item<QFrame>(window,"editorApplyDivider");
        canvas->select({});settle(); // the driving side is the network's: shown when nothing is selected
        require(divider->frameShape()==QFrame::HLine&&divider->isVisible(),"Apply divider missing");
        require(side->y()<divider->y()&&divider->y()<level->y()&&level->y()-divider->y()>=8,"Divider does not separate driving side from Apply");
        auto revision=window.history().revision();
        side->setCurrentIndex(1-side->currentIndex());settle();
        require(window.history().revision()==revision+1,"Driving side no longer commits immediately");
        canvas->select(window.history().document().network.links.front().id);settle();revision=window.history().revision();
        require(!side->isVisible()&&!divider->isVisible()&&level->isVisible(),"A Link's display shows the network's driving side");
        require(level->count()>1,"Level fixture has one choice");
        level->setCurrentIndex((level->currentIndex()+1)%level->count());settle();
        require(window.history().revision()==revision,"Level committed without Apply");
        item<QAction>(window,"editorApplyDisplay")->trigger();settle();
        require(window.history().revision()==revision+1,"Apply did not commit the level");
        revision=window.history().revision();
        auto* name=item<QLineEdit>(window,"editorName");name->setFocus();name->selectAll();QTest::keyClicks(name,"renamed");settle();
        require(window.history().revision()==revision,"Name committed before editing finished");
        QTest::keyClick(name,Qt::Key_Return);settle();
        require(window.history().revision()==revision+1,"Name did not commit on editing finished");
        // D863: headings in both languages; each folds its rows, keeps its state over a new selection and says its value.
        for(int lang:{0,1}) {
            language->setCurrentIndex(lang);settle();
            for(const auto* key:sections)require(!item<QAction>(window,key)->text().isEmpty(),"A Properties heading is untranslated");
        }
        language->setCurrentIndex(0);settle();
        auto* count=item<QWidget>(window,"editorLaneCount");auto* lanes=item<QToolButton>(window,"editorLanesSectionToggle");
        require(count->isVisible()&&lanes->isVisible(),"Setup: the lanes section is not open");
        lanes->click();settle();require(!count->isVisible()&&lanes->isVisible(),"A heading did not fold its section");
        require(lanes->accessibleDescription().contains(QString::fromUtf8("×")),"A folded heading does not say its value");
        const auto connectorId=window.history().document().network.connectors.front().id,linkId=window.history().document().network.links.front().id;
        canvas->select(connectorId);settle();
        require(!lanes->isVisible()&&item<QWidget>(window,"editorConnectorFrom")->isVisible()&&!item<QWidget>(window,"editorLinkSpeed")->isVisible(),"A Connector shows a Link's sections, or not its own");
        canvas->select(linkId);settle();require(lanes->isVisible()&&!count->isVisible()&&!item<QWidget>(window,"editorConnectorFrom")->isVisible(),"The fold was not kept");
        lanes->click();canvas->select({});settle();
        require(count->isVisible()&&item<QWidget>(window,"editorDefaultWidth")->isVisible()&&!item<QWidget>(window,"editorLaneWidths")->isVisible()&&!item<QWidget>(window,"editorId")->isVisible(),
                "Nothing selected does not show the next Link's lanes alone");
        require(lanes->text()=="Next drawn Link","The next Link's section is not named");
        item<QComboBox>(window,"editorTool")->setCurrentIndex(5);settle();
        require(item<QWidget>(window,"editorConnectorFrom")->isVisible()&&!lanes->isVisible(),"The Connector tool does not show its form");
        item<QComboBox>(window,"editorTool")->setCurrentIndex(4);settle();
        require(item<QWidget>(window,"editorImageX")->isVisible(),"Calibrate does not show the image's placement");
        item<QComboBox>(window,"editorTool")->setCurrentIndex(0);settle();
        auto* from=item<QWidget>(window,"editorFromPosition");auto* connectorForm=qobject_cast<QFormLayout*>(from->parentWidget()->layout());
        require(connectorForm&&rowOf(connectorForm,item<QWidget>(window,"editorToLaneCount"))<rowOf(connectorForm,from),"Connector positions are not with the attachments");
        std::cout<<"Properties: shared column, narrow reflow, divider, commit boundaries, headings and subjects passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
