#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;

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
    explicit PaginationBar(QWidget *parent = nullptr);

    int page() const { return m_page; }
    int pageSize() const { return m_pageSize; }

    /// 跳转到指定页 (总是发出 pageChanged, 即使页码没变, 便于页面强制刷新)
    void goTo(int page);

    /// 查询后回填总记录数; 当前页越界时自动收敛到最后一页并发出 pageChanged
    void setTotalCount(int total);

signals:
    void pageChanged(int page);           ///< 页码或每页条数变化时发出

private:
    int maxPage() const;
    void updateWidgets();

    QLabel *m_infoLabel;                  ///< "共 X 条  第 Y/Z 页"
    QComboBox *m_sizeCombo;               ///< 每页条数
    QPushButton *m_firstButton;
    QPushButton *m_prevButton;
    QPushButton *m_nextButton;
    QPushButton *m_lastButton;

    int m_page = 1;
    int m_pageSize = 10;
    int m_total = 0;
};
