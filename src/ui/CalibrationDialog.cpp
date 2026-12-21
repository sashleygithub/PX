#include "ui/CalibrationDialog.h"

#include "model/ProfileFile.h"
#include "render/DisplayImage.h"

#include <QDialogButtonBox>
#include <algorithm>
#include <QFileDialog>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

CalibrationDialog::CalibrationDialog(const ProfileFit &fit, const ProfileFit &camera,
                                     const ColorChecker::Sample samples[ColorChecker::kPatches],
                                     const QByteArray &displayProfile,
                                     const QString &suggestedPath, QWidget *parent)
    : QDialog(parent), m_fit(fit), m_suggestedPath(suggestedPath)
{
    setWindowTitle(tr("ColorChecker Calibration"));
    auto *layout = new QVBoxLayout(this);   // the layout belongs to the dialog

    const double *wb = fit.profile.whiteBalance;
    auto *summary = new QLabel(
        tr("<p><b>Average difference ΔE %1</b>, largest %2 (%3).<br>"
           "The camera's own profile, on the same patches: average %4, largest %5.</p>"
           "<p>Under 2 is good; 1 is about the smallest difference an eye sees side "
           "by side.<br>White balance from the gray patches: red × %6, blue × %7.</p>")
            .arg(fit.meanDeltaE, 0, 'f', 2)
            .arg(fit.maxDeltaE, 0, 'f', 2)
            .arg(QString::fromUtf8(ColorChecker::patchName(int(
                std::max_element(fit.deltaE, fit.deltaE + ColorChecker::kPatches) - fit.deltaE))))
            .arg(camera.meanDeltaE, 0, 'f', 2)
            .arg(camera.maxDeltaE, 0, 'f', 2)
            .arg(wb[0], 0, 'f', 3)
            .arg(wb[2], 0, 'f', 3),
        this);
    layout->addWidget(summary);

    // Warnings: a sample area off its patch, or clipped.
    QStringList warnings;
    for (int i = 0; i < ColorChecker::kPatches; ++i) {
        if (samples[i].clipped)
            warnings << tr("%1 is clipped and was left out.").arg(ColorChecker::patchName(i));
        else if (samples[i].spread > 0.15)
            warnings << tr("%1 is uneven: is its sample area on the patch?")
                            .arg(ColorChecker::patchName(i));
    }
    if (!warnings.isEmpty()) {
        auto *warning = new QLabel(warnings.join("<br>"), this);
        warning->setStyleSheet("color: #c0392b;");
        layout->addWidget(warning);
    }

    auto *table = new QTableWidget(ColorChecker::kPatches, 4, this);
    table->setHorizontalHeaderLabels({tr("Patch"), tr("Card"), tr("PX"), tr("ΔE 2000")});
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    for (int i = 0; i < ColorChecker::kPatches; ++i) {
        const ColorMath::Vec3 card = ColorChecker::referenceLab(i);
        const ColorMath::Vec3 &result = fit.resultLab[i];
        table->setItem(i, 0, new QTableWidgetItem(QString::fromUtf8(ColorChecker::patchName(i))));
        auto *cardSwatch = new QTableWidgetItem;
        cardSwatch->setBackground(labToDisplayColor(card.v[0], card.v[1], card.v[2], displayProfile));
        table->setItem(i, 1, cardSwatch);
        auto *resultSwatch = new QTableWidgetItem;
        resultSwatch->setBackground(
            labToDisplayColor(result.v[0], result.v[1], result.v[2], displayProfile));
        table->setItem(i, 2, resultSwatch);
        auto *error = new QTableWidgetItem(QString::number(fit.deltaE[i], 'f', 2));
        error->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table->setItem(i, 3, error);
    }
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->setColumnWidth(1, 70);
    table->setColumnWidth(2, 70);
    table->setMinimumHeight(420);
    layout->addWidget(table);

    auto *buttons = new QDialogButtonBox(this);
    QPushButton *save = buttons->addButton(tr("Save Profile…"), QDialogButtonBox::ActionRole);
    QPushButton *apply = buttons->addButton(tr("Apply to This Photo"), QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Close);
    apply->setDefault(true);
    connect(save, &QPushButton::clicked, this, [this] { saveProfile(); });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
    resize(520, 700);
}

void CalibrationDialog::saveProfile()
{
    const QString path = QFileDialog::getSaveFileName(
        this, tr("Save Profile"), m_suggestedPath,
        tr("PX camera profile (*.%1)").arg(ProfileFile::kSuffix));
    if (path.isEmpty())
        return;
    QString error;
    if (!ProfileFile::save(m_fit.profile, path, &error)) {
        QMessageBox::warning(this, tr("Save Profile"), error);
        return;
    }
    m_savedPath = path;
}
