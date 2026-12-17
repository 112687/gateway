import onnx

model = onnx.load("models/arcface.onnx")

onnx.checker.check_model(model)

print("===== Inputs =====")
for item in model.graph.input:
    print(item.name)
    print(item.type.tensor_type.shape)

print("===== Outputs =====")
for item in model.graph.output:
    print(item.name)
    print(item.type.tensor_type.shape)

print("===== Opset =====")
for item in model.opset_import:
    print(item.version)