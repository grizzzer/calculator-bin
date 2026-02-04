#pragma once

#include "types.h"
#include "calculator_engine.h"
#include "expression_parser.h"
#include "history_manager.h"

#include <QMainWindow>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QButtonGroup>
#include <QRadioButton>
#include <QComboBox>
#include <QListWidget>
#include <QStackedWidget>
#include <QKeyEvent>
#include <memory>
#include <unordered_map>

namespace calc {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void on_digit_clicked();
    void on_operator_clicked();
    void on_function_clicked();
    void on_equals_clicked();
    void on_clear_clicked();
    void on_clear_entry_clicked();
    void on_backspace_clicked();
    void on_sign_toggle_clicked();
    
    void on_mode_changed(int index);
    void on_base_changed(int index);
    void on_word_size_changed(int index);
    void on_angle_mode_changed(bool degrees);
    
    void on_history_item_clicked(QListWidgetItem* item);
    void on_clear_history_clicked();
    
    void on_memory_store();
    void on_memory_recall();
    void on_memory_clear();
    void on_memory_add();
    void on_memory_subtract();

private:
    void setup_ui();
    void setup_menu_bar();
    void setup_display_area();
    void setup_mode_selector();
    void setup_base_selector();
    void setup_word_size_selector();
    void setup_button_panels();
    void setup_standard_panel();
    void setup_programmer_panel();
    void setup_scientific_panel();
    void setup_history_panel();
    void setup_status_bar();
    
    QPushButton* create_button(const QString& text, 
                               const QString& style_class = "",
                               const QString& tooltip = "");
    void add_button_to_grid(QGridLayout* layout, 
                           QPushButton* button, 
                           int row, int col, 
                           int row_span = 1, 
                           int col_span = 1);
    
    void update_display();
    void update_button_states();
    void update_history_list();
    void show_error(const std::string& message);
    void clear_error();
    
    void append_to_expression(const QString& text);
    void evaluate_expression();
    void format_and_display_result(const Value& result);
    
    QString format_for_base(int64_t value, NumberBase base) const;
    void update_base_displays(int64_t value);
    
    void apply_styles();
    
    std::unique_ptr<CalculatorEngine> engine_;
    std::unique_ptr<ExpressionParser> parser_;
    std::unique_ptr<HistoryManager> history_;
    
    QString current_expression_;
    std::optional<Value> last_result_;
    std::optional<Value> memory_value_;
    NumberBase current_base_{NumberBase::Decimal};
    CalculatorMode current_mode_{CalculatorMode::Standard};
    WordSize current_word_size_{WordSize::QWord};
    bool has_error_{false};
    bool result_displayed_{false};
    
    QLineEdit* expression_display_{nullptr};
    QLabel* result_display_{nullptr};
    QLabel* binary_display_{nullptr};
    QLabel* octal_display_{nullptr};
    QLabel* decimal_display_{nullptr};
    QLabel* hex_display_{nullptr};
    QLabel* memory_indicator_{nullptr};
    
    QComboBox* mode_selector_{nullptr};
    QButtonGroup* base_group_{nullptr};
    QComboBox* word_size_selector_{nullptr};
    QRadioButton* degrees_radio_{nullptr};
    QRadioButton* radians_radio_{nullptr};
    
    QStackedWidget* button_stack_{nullptr};
    QWidget* standard_panel_{nullptr};
    QWidget* programmer_panel_{nullptr};
    QWidget* scientific_panel_{nullptr};
    
    QListWidget* history_list_{nullptr};
    
    std::unordered_map<QString, QPushButton*> all_buttons_;
    std::vector<QPushButton*> hex_buttons_;
    std::vector<QPushButton*> digit_buttons_;
};

} // namespace calc
