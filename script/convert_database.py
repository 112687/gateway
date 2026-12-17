from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent

INPUT = ROOT / "database/face_database_onnx.npz"
OUTPUT = ROOT / "database/face_database_onnx.txt"

with np.load(INPUT, allow_pickle=False) as data:
    names = data["names"]
    features = data["features"]

    # 检查特征维度
    if features.shape != (len(names), 128):
        raise ValueError("人脸特征维度错误")

    if not np.isfinite(features).all():
        raise ValueError("存在无效特征值")

    with open(OUTPUT, "w", encoding="utf-8") as f:
        for name, feature in zip(names, features):
            values = " ".join(f"{v:.9g}" for v in feature)
            f.write(f"{name} {values}\n")

    print("数据库转换成功")
    print("注册人数:", len(names))
    print("特征维度:", features.shape[1])
    print("输出路径:", OUTPUT)
    