from rknn.api import RKNN

ONNX_MODEL = "models/arcface.onnx"
RKNN_MODEL = "models/arcface.rknn"

rknn = RKNN(verbose=True)

try:
    # 1. 配置目标平台
    print("========== Config ==========")

    ret = rknn.config(
        target_platform="rk3588"
    )

    if ret != 0:
        raise RuntimeError("RKNN config failed")

    # 2. 加载 ONNX 模型
    print("========== Load ONNX ==========")

    ret = rknn.load_onnx(model=ONNX_MODEL)

    if ret != 0:
        raise RuntimeError("Load ONNX failed")

    # 3. 构建模型，暂不进行 INT8 量化
    print("========== Build RKNN ==========")

    ret = rknn.build(do_quantization=False)

    if ret != 0:
        raise RuntimeError("Build RKNN failed")

    # 4. 导出 RKNN 模型
    print("========== Export RKNN ==========")

    ret = rknn.export_rknn(RKNN_MODEL)

    if ret != 0:
        raise RuntimeError("Export RKNN failed")

    print("ArcFace RKNN 模型转换成功")

finally:
    rknn.release()