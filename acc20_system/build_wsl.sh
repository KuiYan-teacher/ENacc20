#!/usr/bin/env bash
set -euo pipefail

source_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
build_dir="${1:-${source_dir}/Wsl_build}"
qmake_bin="${ACC20_QMAKE:-${QMAKE:-}}"

if [[ -z "${qmake_bin}" ]]; then
    qmake_bin="$(command -v qmake || true)"
fi

if [[ -z "${qmake_bin}" || ! -x "${qmake_bin}" ]]; then
    echo "错误：未找到可执行的 qmake。" >&2
    echo "请安装 qt5-qmake，或设置 ACC20_QMAKE=/path/to/Qt5/qmake。" >&2
    exit 2
fi

qt_version="$(${qmake_bin} -query QT_VERSION 2>/dev/null || true)"
if [[ "${qt_version}" != 5.* ]]; then
    echo "错误：ACC20 当前要求 Qt 5，检测到 Qt ${qt_version:-unknown}。" >&2
    echo "当前 qmake：${qmake_bin}" >&2
    exit 3
fi

projects=(
    common dpu_esu dpu_rpmu dpu_mei dpu_dgu dpu_ltu
    dpu_local dpu_ecr dpu_bridge system_test
)

mkdir -p "${build_dir}"
for project in "${projects[@]}"; do
    mkdir -p "${build_dir}/${project}"
done

jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)"

echo "ACC20 source : ${source_dir}"
echo "Build output : ${build_dir}"
echo "qmake        : ${qmake_bin} (Qt ${qt_version})"

cd "${build_dir}"
"${qmake_bin}" "${source_dir}/acc20_system.pro"
make -j"${jobs}"

echo "ACC20 全工程构建完成。"
