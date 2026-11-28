#pragma once

#include <QWidget>   // 本类继承 QWidget(可嵌入任意页面的公共部件)

class QComboBox;      // 前向声明: 每页条数下拉框
class QLabel;         // 前向声明: 页码信息标签
class QPushButton;    // 前向声明: 翻页按钮

/**
 * @brief 通用分页栏组件（界面层公共部件）
 *
 * 提供: 首页/上一页/下一页/末页 按钮 + 页码信息 + 每页条数下拉(10/20/40/60)
 *
 * 使用方式: 页面把分页条当作页码/条数的唯一数据源,
 *   - refresh() 里通过 page() / pageSize() 取值查询
 *   - 查询完成后调用 setTotalCount(total) 回填总数 (页码越界会自动收敛并重发 pageChanged)
 *   - 需要跳转时调用 goTo(1) 之类, 组件总是发出 pageChanged 信号驱动页面刷新
 */
class PaginationBar : public QWidget
{
    Q_OBJECT

public:
    /// 构造分页栏 (搭建按钮/标签/下拉框并连接信号)
    explicit PaginationBar(QWidget *parent = nullptr);

    /// 当前页码 (页面查询时取用)
    int page() const { return m_page; }

    /// 当前每页条数 (页面查询时取用)
    int pageSize() const { return m_pageSize; }

    /// 跳转到指定页 (总是发出 pageChanged, 即使页码没变, 便于页面强制刷新)
    void goTo(int page);

    /// 查询后回填总记录数; 当前页越界时自动收敛到最后一页并发出 pageChanged
    void setTotalCount(int total);

signals:
    void pageChanged(int page);           ///< 页码或每页条数变化时发出

private:
    /// 计算最大页码 (至少 1)
    int maxPage() const;

    /// 刷新页码文案与按钮可用状态
    void updateWidgets();

    QLabel *m_infoLabel;                  ///< "共 X 条  第 Y/Z 页"
    QComboBox *m_sizeCombo;               ///< 每页条数
    QPushButton *m_firstButton;           ///< 首页按钮
    QPushButton *m_prevButton;            ///< 上一页按钮
    QPushButton *m_nextButton;            ///< 下一页按钮
    QPushButton *m_lastButton;            ///< 末页按钮

    int m_page = 1;                       ///< 当前页码
    int m_pageSize = 10;                  ///< 当前每页条数
    int m_total = 0;                      ///< 最近一次回填的总记录数
};
