#include "mainwindow.h"
#include <QMenuBar>
#include <QStatusBar>
#include <QApplication>
#include <QClipboard>
#include <QMessageBox>

namespace calc {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent),
    engine_(std::make_unique<CalculatorEngine>()),
    parser_(std::make_unique<ExpressionParser>(*engine_)),
    history_(std::make_unique<HistoryManager>()) {
    setWindowTitle("Advanced Calculator");
    setMinimumSize(520, 580);
    resize(680, 680);
    setup_ui(); setup_menu_bar(); setup_status_bar(); apply_styles();
    expression_display_->setFocus();
}

void MainWindow::setup_ui() {
    auto* cw = new QWidget(this); setCentralWidget(cw);
    auto* ml = new QHBoxLayout(cw); ml->setContentsMargins(8,8,8,8); ml->setSpacing(8);
    auto* cp = new QWidget(); auto* cl = new QVBoxLayout(cp); cl->setContentsMargins(0,0,0,0); cl->setSpacing(6);
    
    setup_display_area(); cl->addWidget(expression_display_); cl->addWidget(result_display_);
    setup_mode_selector(); cl->addWidget(mode_selector_);
    
    auto* ol = new QHBoxLayout(); setup_base_selector(); setup_word_size_selector();
    auto* bg = new QGroupBox("Base"); auto* bl = new QHBoxLayout(bg); bl->setContentsMargins(4,4,4,4);
    for (auto* b : base_group_->buttons()) bl->addWidget(b);
    auto* ag = new QGroupBox("Angle"); auto* al = new QHBoxLayout(ag); al->setContentsMargins(4,4,4,4);
    degrees_radio_ = new QRadioButton("DEG"); radians_radio_ = new QRadioButton("RAD");
    degrees_radio_->setChecked(true); al->addWidget(degrees_radio_); al->addWidget(radians_radio_);
    connect(degrees_radio_, &QRadioButton::toggled, this, &MainWindow::on_angle_mode_changed);
    ol->addWidget(bg); ol->addWidget(word_size_selector_); ol->addWidget(ag); ol->addStretch(); cl->addLayout(ol);
    
    auto* bd = new QGroupBox("Number Representations"); auto* bdl = new QGridLayout(bd); bdl->setContentsMargins(6,10,6,6);
    binary_display_=new QLabel("0"); octal_display_=new QLabel("0"); decimal_display_=new QLabel("0"); hex_display_=new QLabel("0");
    for (auto* l : {binary_display_,octal_display_,decimal_display_,hex_display_}) { l->setTextInteractionFlags(Qt::TextSelectableByMouse); l->setFont(QFont("Consolas",9)); l->setWordWrap(true); }
    bdl->addWidget(new QLabel("BIN:"),0,0); bdl->addWidget(binary_display_,0,1);
    bdl->addWidget(new QLabel("OCT:"),1,0); bdl->addWidget(octal_display_,1,1);
    bdl->addWidget(new QLabel("DEC:"),2,0); bdl->addWidget(decimal_display_,2,1);
    bdl->addWidget(new QLabel("HEX:"),3,0); bdl->addWidget(hex_display_,3,1);
    cl->addWidget(bd);
    
    setup_button_panels(); cl->addWidget(button_stack_,1);
    memory_indicator_ = new QLabel(""); memory_indicator_->setStyleSheet("color:#66bb6a;font-weight:bold;"); cl->addWidget(memory_indicator_);
    ml->addWidget(cp, 3); setup_history_panel(); ml->addWidget(history_list_, 1); update_button_states();
}

void MainWindow::setup_menu_bar() {
    auto* fm = menuBar()->addMenu("&File");
    connect(fm->addAction("&Clear History"), &QAction::triggered, this, &MainWindow::on_clear_history_clicked);
    fm->addSeparator();
    auto* ea = fm->addAction("E&xit"); ea->setShortcut(QKeySequence::Quit); connect(ea, &QAction::triggered, this, &QWidget::close);
    auto* em = menuBar()->addMenu("&Edit");
    auto* ca = em->addAction("&Copy"); ca->setShortcut(QKeySequence::Copy);
    connect(ca, &QAction::triggered, [this](){ if(last_result_) QApplication::clipboard()->setText(QString::fromStdString(engine_->format_value(*last_result_,current_base_))); });
    auto* hm = menuBar()->addMenu("&Help");
    connect(hm->addAction("&About"), &QAction::triggered, [this](){ QMessageBox::about(this,"About","<h2>Advanced Calculator</h2><p>Hover buttons for help!</p>"); });
}

void MainWindow::setup_display_area() {
    expression_display_ = new QLineEdit(); expression_display_->setPlaceholderText("Enter expression...");
    expression_display_->setFont(QFont("Consolas",14)); expression_display_->setMinimumHeight(40);
    expression_display_->setAlignment(Qt::AlignRight);
    connect(expression_display_, &QLineEdit::returnPressed, this, &MainWindow::on_equals_clicked);
    result_display_ = new QLabel("0"); result_display_->setFont(QFont("Consolas",24,QFont::Bold));
    result_display_->setMinimumHeight(50); result_display_->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    result_display_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    result_display_->setStyleSheet("QLabel{background:#2d2d2d;border:1px solid #444;border-radius:5px;padding:8px;color:#4fc3f7}");
}

void MainWindow::setup_mode_selector() {
    mode_selector_ = new QComboBox();
    mode_selector_->addItem("Standard",0); mode_selector_->addItem("Programmer",1); mode_selector_->addItem("Scientific",2);
    mode_selector_->setMinimumHeight(30);
    connect(mode_selector_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::on_mode_changed);
}

void MainWindow::setup_base_selector() {
    base_group_ = new QButtonGroup(this);
    auto* b1=new QRadioButton("BIN"); auto* b2=new QRadioButton("OCT"); auto* b3=new QRadioButton("DEC"); auto* b4=new QRadioButton("HEX");
    base_group_->addButton(b1,2); base_group_->addButton(b2,8); base_group_->addButton(b3,10); base_group_->addButton(b4,16);
    b3->setChecked(true);
    connect(base_group_, QOverload<int>::of(&QButtonGroup::idClicked), this, &MainWindow::on_base_changed);
}

void MainWindow::setup_word_size_selector() {
    word_size_selector_ = new QComboBox();
    word_size_selector_->addItem("BYTE",8); word_size_selector_->addItem("WORD",16);
    word_size_selector_->addItem("DWORD",32); word_size_selector_->addItem("QWORD",64);
    word_size_selector_->setCurrentIndex(3);
    connect(word_size_selector_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::on_word_size_changed);
}

void MainWindow::setup_button_panels() {
    button_stack_ = new QStackedWidget();
    setup_standard_panel(); setup_programmer_panel(); setup_scientific_panel();
    button_stack_->addWidget(standard_panel_); button_stack_->addWidget(programmer_panel_); button_stack_->addWidget(scientific_panel_);
}

QPushButton* MainWindow::create_button(const QString& t, const QString& sc, const QString& tip) {
    auto* b = new QPushButton(t); b->setMinimumSize(42,38); b->setFont(QFont("Segoe UI",10));
    b->setProperty("styleClass",sc); if(!tip.isEmpty()) b->setToolTip(tip);
    all_buttons_[t]=b; return b;
}

void MainWindow::add_button_to_grid(QGridLayout* l, QPushButton* b, int r, int c, int rs, int cs) { l->addWidget(b,r,c,rs,cs); }

void MainWindow::setup_standard_panel() {
    standard_panel_ = new QWidget(); auto* l = new QGridLayout(standard_panel_); l->setSpacing(4);
    auto* mc=create_button("MC","memory","Memory Clear"); auto* mr=create_button("MR","memory","Memory Recall");
    auto* ms=create_button("MS","memory","Memory Store"); auto* mp=create_button("M+","memory","Memory Add"); auto* mm=create_button("M-","memory","Memory Sub");
    connect(mc,&QPushButton::clicked,this,&MainWindow::on_memory_clear); connect(mr,&QPushButton::clicked,this,&MainWindow::on_memory_recall);
    connect(ms,&QPushButton::clicked,this,&MainWindow::on_memory_store); connect(mp,&QPushButton::clicked,this,&MainWindow::on_memory_add);
    connect(mm,&QPushButton::clicked,this,&MainWindow::on_memory_subtract);
    l->addWidget(mc,0,0); l->addWidget(mr,0,1); l->addWidget(ms,0,2); l->addWidget(mp,0,3); l->addWidget(mm,0,4);
    auto* ce=create_button("CE","clear","Clear Entry"); auto* c=create_button("C","clear","Clear All"); auto* bk=create_button("<-","clear","Backspace");
    connect(ce,&QPushButton::clicked,this,&MainWindow::on_clear_entry_clicked); connect(c,&QPushButton::clicked,this,&MainWindow::on_clear_clicked);
    connect(bk,&QPushButton::clicked,this,&MainWindow::on_backspace_clicked);
    l->addWidget(ce,1,0); l->addWidget(c,1,1); l->addWidget(bk,1,2);
    auto* dv=create_button("/","operator","Division"); auto* md=create_button("%","operator","Modulo: 7%3=1");
    connect(dv,&QPushButton::clicked,this,&MainWindow::on_operator_clicked); connect(md,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
    l->addWidget(dv,1,3); l->addWidget(md,1,4);
    QStringList ns={"7","8","9","*","(","4","5","6","-",")","1","2","3","+","^","+/-","0",".","="};
    int r=2,co=0; for(const auto& t:ns) {
        QString sc=(t>="0"&&t<="9"||t==".")?"digit":(t=="=")?"equals":"operator";
        auto* b=create_button(t,sc,t=="^"?"Power: 2^3=8":"");
        if(sc=="digit"){connect(b,&QPushButton::clicked,this,&MainWindow::on_digit_clicked);digit_buttons_.push_back(b);}
        else if(t=="=")connect(b,&QPushButton::clicked,this,&MainWindow::on_equals_clicked);
        else if(t=="+/-")connect(b,&QPushButton::clicked,this,&MainWindow::on_sign_toggle_clicked);
        else connect(b,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
        l->addWidget(b,r,co); if(++co>=5){co=0;r++;}
    }
}

void MainWindow::setup_programmer_panel() {
    programmer_panel_ = new QWidget(); auto* l = new QGridLayout(programmer_panel_); l->setSpacing(4);
    QStringList hx={"A","B","C","D","E","F"}; int co=0;
    for(const auto& h:hx){auto* b=create_button(h,"hex","Hex "+h);connect(b,&QPushButton::clicked,this,&MainWindow::on_digit_clicked);l->addWidget(b,0,co++);hex_buttons_.push_back(b);}
    auto* an=create_button("AND","bitwise","AND(&): 5&3=1\n0101&0011=0001");
    auto* or_=create_button("OR","bitwise","OR(|): 5|3=7\n0101|0011=0111");
    auto* xr=create_button("XOR","bitwise","XOR: 5^3=6\n0101^0011=0110");
    auto* nt=create_button("NOT","bitwise","NOT(~): inverts bits");
    auto* sl=create_button("<<","bitwise","Left Shift: 5<<2=20");
    auto* sr=create_button(">>","bitwise","Right Shift: 20>>2=5");
    for(auto* b:{an,or_,xr,nt,sl,sr})connect(b,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
    l->addWidget(an,1,0);l->addWidget(or_,1,1);l->addWidget(xr,1,2);l->addWidget(nt,1,3);l->addWidget(sl,1,4);l->addWidget(sr,1,5);
    auto* la=create_button("&&","logical","Logic AND: 5&&3=1");
    auto* lo=create_button("||","logical","Logic OR: 5||0=1");
    auto* ln=create_button("!","logical","Logic NOT: !5=0");
    connect(la,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
    connect(lo,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
    connect(ln,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
    l->addWidget(la,2,0);l->addWidget(lo,2,1);l->addWidget(ln,2,2);
    auto* eq=create_button("==","compare","Equal: 5==5=1");
    auto* ne=create_button("!=","compare","NotEq: 5!=3=1");
    auto* le=create_button("<=","compare","LessEq: 3<=5=1");
    auto* lt=create_button("<","compare","Less: 3<5=1");
    auto* gt=create_button(">","compare","Greater: 5>3=1");
    auto* ge=create_button(">=","compare","GreatEq: 5>=5=1");
    for(auto* b:{eq,ne,le,lt,gt,ge})connect(b,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
    l->addWidget(eq,2,3);l->addWidget(ne,2,4);l->addWidget(le,2,5);
    l->addWidget(lt,3,0);l->addWidget(gt,3,1);l->addWidget(ge,3,2);
    auto* c=create_button("C","clear","Clear"); auto* bk=create_button("<-","clear","Back");
    connect(c,&QPushButton::clicked,this,&MainWindow::on_clear_clicked);
    connect(bk,&QPushButton::clicked,this,&MainWindow::on_backspace_clicked);
    l->addWidget(c,3,4);l->addWidget(bk,3,5);
    QStringList ns={"7","8","9","/","(",")", "4","5","6","*","+","-", "1","2","3","%","","=", "","0"};
    int r=4;co=0;for(const auto& t:ns){if(t.isEmpty()){if(++co>=6){co=0;r++;}continue;}
        QString sc=(t>="0"&&t<="9")?"digit":(t=="=")?"equals":"operator";
        auto* b=create_button(t,sc,"");
        if(t>="0"&&t<="9")connect(b,&QPushButton::clicked,this,&MainWindow::on_digit_clicked);
        else if(t=="=")connect(b,&QPushButton::clicked,this,&MainWindow::on_equals_clicked);
        else connect(b,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
        l->addWidget(b,r,co);if(++co>=6){co=0;r++;}}
}

void MainWindow::setup_scientific_panel() {
    scientific_panel_ = new QWidget(); auto* l = new QGridLayout(scientific_panel_); l->setSpacing(4);
    QStringList fn={"sin","cos","tan","asin","acos","atan","log","ln","log2","sqrt","abs","exp","fact","floor","ceil"};
    QStringList tp={"Sine","Cosine","Tangent","ArcSin","ArcCos","ArcTan","Log10","NatLog","Log2","SqRoot","Absolute","e^x","n!","RoundDn","RoundUp"};
    int r=0,co=0;for(int i=0;i<fn.size();i++){
        auto* b=create_button(fn[i],"function",tp[i]);
        connect(b,&QPushButton::clicked,this,&MainWindow::on_function_clicked);
        l->addWidget(b,r,co);if(++co>=6){co=0;r++;}}
    auto* c=create_button("C","clear","Clear");auto* bk=create_button("<-","clear","Back");
    connect(c,&QPushButton::clicked,this,&MainWindow::on_clear_clicked);connect(bk,&QPushButton::clicked,this,&MainWindow::on_backspace_clicked);
    l->addWidget(c,r,co++);l->addWidget(bk,r,co++);r++;co=0;
    QStringList ns={"7","8","9","/","(",")", "4","5","6","*","+","-", "1","2","3","%","^","=", "+/-","0","."};
    for(const auto& t:ns){QString sc=((t>="0"&&t<="9")||t==".")?"digit":(t=="=")?"equals":"operator";
        auto* b=create_button(t,sc,t=="^"?"Power":"");
        if((t>="0"&&t<="9")||t==".")connect(b,&QPushButton::clicked,this,&MainWindow::on_digit_clicked);
        else if(t=="=")connect(b,&QPushButton::clicked,this,&MainWindow::on_equals_clicked);
        else if(t=="+/-")connect(b,&QPushButton::clicked,this,&MainWindow::on_sign_toggle_clicked);
        else connect(b,&QPushButton::clicked,this,&MainWindow::on_operator_clicked);
        l->addWidget(b,r,co);if(++co>=6){co=0;r++;}}
}

void MainWindow::setup_history_panel() {
    history_list_ = new QListWidget(); history_list_->setMinimumWidth(180); history_list_->setAlternatingRowColors(true);
    connect(history_list_, &QListWidget::itemDoubleClicked, this, &MainWindow::on_history_item_clicked);
}

void MainWindow::setup_status_bar() { statusBar()->showMessage("Ready"); }

void MainWindow::apply_styles() {
    setStyleSheet(R"(QMainWindow{background:#1a1a1a}QWidget{background:#1a1a1a;color:#e0e0e0}
QPushButton{border:1px solid #444;border-radius:4px;padding:5px;background:#2d2d2d;color:#e0e0e0}
QPushButton:hover{background:#3d3d3d;border-color:#666}QPushButton:pressed{background:#4d4d4d}
QPushButton[styleClass="digit"]{background:#363636;color:#fff;font-weight:bold}
QPushButton[styleClass="operator"]{background:#1e3a5f;color:#64b5f6}
QPushButton[styleClass="equals"]{background:#1565C0;color:#fff;font-weight:bold}
QPushButton[styleClass="clear"]{background:#4a1a1a;color:#ff6b6b}
QPushButton[styleClass="memory"]{background:#1a3a1a;color:#66bb6a;font-size:9px}
QPushButton[styleClass="function"]{background:#3d2a1a;color:#ffb74d;font-size:9px}
QPushButton[styleClass="bitwise"]{background:#2d1a3d;color:#ce93d8}
QPushButton[styleClass="logical"]{background:#1a3d3d;color:#4dd0e1}
QPushButton[styleClass="compare"]{background:#3d1a2d;color:#f48fb1}
QPushButton[styleClass="hex"]{background:#3d3a1a;color:#ffd54f;font-weight:bold}
QPushButton:disabled{background:#1a1a1a;color:#555}
QLineEdit{border:2px solid #444;border-radius:4px;padding:5px;background:#2d2d2d;color:#fff}
QLineEdit:focus{border-color:#1565C0}QLabel{color:#e0e0e0;background:transparent}
QGroupBox{font-weight:bold;border:1px solid #444;border-radius:4px;margin-top:8px;padding-top:8px;color:#888}
QListWidget{border:1px solid #444;border-radius:4px;background:#2d2d2d;color:#e0e0e0;font-size:9px}
QListWidget::item:selected{background:#1565C0;color:#fff}
QComboBox{border:1px solid #444;border-radius:4px;padding:4px;background:#2d2d2d;color:#e0e0e0}
QComboBox QAbstractItemView{background:#2d2d2d;color:#e0e0e0;selection-background-color:#1565C0}
QRadioButton{color:#e0e0e0}QRadioButton::indicator:checked{background:#1565C0}
QMenuBar{background:#2d2d2d;color:#e0e0e0}QMenu{background:#2d2d2d;color:#e0e0e0}
QStatusBar{background:#2d2d2d;color:#888}QToolTip{background:#2d2d2d;color:#ff6b6b;border:1px solid #ff6b6b;padding:4px})");
}

void MainWindow::on_digit_clicked(){auto* b=qobject_cast<QPushButton*>(sender());if(!b)return;if(result_displayed_){current_expression_.clear();result_displayed_=false;}append_to_expression(b->text());}
void MainWindow::on_operator_clicked(){auto* b=qobject_cast<QPushButton*>(sender());if(!b)return;QString o=b->text();
if(o=="AND")o=" & ";else if(o=="OR")o=" | ";else if(o=="XOR")o=" xor ";else if(o=="NOT")o="~";
else if(o=="<<"||o==">>")o=" "+o+" ";else if(o=="&&"||o=="||"||o=="=="||o=="!="||o=="<"||o==">"||o=="<="||o==">=")o=" "+o+" ";
else if(o=="+"||o=="-"||o=="*"||o=="/"||o=="%"||o=="^")o=" "+o+" ";result_displayed_=false;append_to_expression(o);}
void MainWindow::on_function_clicked(){auto* b=qobject_cast<QPushButton*>(sender());if(!b)return;append_to_expression(b->text()+"(");result_displayed_=false;}
void MainWindow::on_equals_clicked(){evaluate_expression();}
void MainWindow::on_clear_clicked(){current_expression_.clear();result_displayed_=false;clear_error();update_display();result_display_->setText("0");}
void MainWindow::on_clear_entry_clicked(){if(!current_expression_.isEmpty()){int p=current_expression_.lastIndexOf(' ');current_expression_=p>=0?current_expression_.left(p):"";update_display();}}
void MainWindow::on_backspace_clicked(){if(!current_expression_.isEmpty()){current_expression_.chop(1);update_display();}}
void MainWindow::on_sign_toggle_clicked(){current_expression_=current_expression_.startsWith('-')?current_expression_.mid(1):"-"+current_expression_;update_display();}
void MainWindow::on_mode_changed(int i){current_mode_=static_cast<CalculatorMode>(mode_selector_->itemData(i).toInt());engine_->set_mode(current_mode_);button_stack_->setCurrentIndex(i);update_button_states();}
void MainWindow::on_base_changed(int i){current_base_=static_cast<NumberBase>(i);update_button_states();if(last_result_)update_base_displays(CalculatorEngine::to_int(*last_result_));}
void MainWindow::on_word_size_changed(int i){current_word_size_=static_cast<WordSize>(word_size_selector_->itemData(i).toInt());engine_->set_word_size(current_word_size_);if(last_result_)update_base_displays(CalculatorEngine::to_int(*last_result_));}
void MainWindow::on_angle_mode_changed(bool d){engine_->set_angle_in_degrees(d);}
void MainWindow::on_history_item_clicked(QListWidgetItem* i){int p=i->text().indexOf(" = ");if(p>0){current_expression_=i->text().left(p);update_display();}}
void MainWindow::on_clear_history_clicked(){history_->clear();update_history_list();}
void MainWindow::on_memory_store(){if(last_result_){memory_value_=*last_result_;memory_indicator_->setText("M");}}
void MainWindow::on_memory_recall(){if(memory_value_)append_to_expression(QString::fromStdString(engine_->format_value(*memory_value_,current_base_)));}
void MainWindow::on_memory_clear(){memory_value_.reset();memory_indicator_->setText("");}
void MainWindow::on_memory_add(){if(last_result_&&memory_value_){auto r=engine_->apply_binary_operator(OperatorType::Add,*memory_value_,*last_result_);if(r)memory_value_=r.value();}else if(last_result_){memory_value_=*last_result_;memory_indicator_->setText("M");}}
void MainWindow::on_memory_subtract(){if(last_result_&&memory_value_){auto r=engine_->apply_binary_operator(OperatorType::Subtract,*memory_value_,*last_result_);if(r)memory_value_=r.value();}}
void MainWindow::keyPressEvent(QKeyEvent* e){if(e->key()==Qt::Key_Escape)on_clear_clicked();else if(e->key()==Qt::Key_Backspace)on_backspace_clicked();else QMainWindow::keyPressEvent(e);}
void MainWindow::update_display(){expression_display_->setText(current_expression_);}
void MainWindow::update_button_states(){bool h=current_base_==NumberBase::Hexadecimal;for(auto* b:hex_buttons_)b->setEnabled(h);for(auto* b:digit_buttons_){QString t=b->text();bool e=true;if(current_base_==NumberBase::Binary)e=(t=="0"||t=="1"||t==".");else if(current_base_==NumberBase::Octal)e=(t>="0"&&t<="7")||t==".";b->setEnabled(e);}}
void MainWindow::update_history_list(){history_list_->clear();for(const auto& e:history_->entries())history_list_->addItem(QString::fromStdString(e.expression)+" = "+QString::fromStdString(e.result));}
void MainWindow::show_error(const std::string& m){has_error_=true;result_display_->setText(QString::fromStdString(m));result_display_->setStyleSheet("QLabel{background:#3d1a1a;border:1px solid #ff6b6b;border-radius:5px;padding:8px;color:#ff6b6b}");statusBar()->showMessage(QString::fromStdString(m));}
void MainWindow::clear_error(){has_error_=false;result_display_->setStyleSheet("QLabel{background:#2d2d2d;border:1px solid #444;border-radius:5px;padding:8px;color:#4fc3f7}");statusBar()->showMessage("Ready");}
void MainWindow::append_to_expression(const QString& t){current_expression_+=t;update_display();}
void MainWindow::evaluate_expression(){if(current_expression_.isEmpty())return;clear_error();auto r=parser_->parse(current_expression_.toStdString(),current_base_);if(!r){show_error(r.error().message);return;}
last_result_=r.value();format_and_display_result(r.value());history_->add_entry(current_expression_.toStdString(),engine_->format_value(r.value(),current_base_),current_mode_,current_base_);update_history_list();
result_displayed_=true;current_expression_=QString::fromStdString(engine_->format_value(r.value(),current_base_));update_display();if(current_mode_==CalculatorMode::Programmer)update_base_displays(CalculatorEngine::to_int(r.value()));}
void MainWindow::format_and_display_result(const Value& r){result_display_->setText(QString::fromStdString(engine_->format_value(r,current_base_)));}
QString MainWindow::format_for_base(int64_t v,NumberBase b)const{return QString::fromStdString(engine_->format_value(v,b));}
void MainWindow::update_base_displays(int64_t v){v=engine_->apply_word_mask(v);binary_display_->setText(format_for_base(v,NumberBase::Binary));octal_display_->setText(format_for_base(v,NumberBase::Octal));decimal_display_->setText(format_for_base(v,NumberBase::Decimal));hex_display_->setText(format_for_base(v,NumberBase::Hexadecimal));}
}
