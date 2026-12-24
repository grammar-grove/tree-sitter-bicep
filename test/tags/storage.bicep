@description('Name prefix')
//^ reference.call
param prefix string = 'demo'
//    ^ definition.variable

var location = resourceGroup().location
//  ^ definition.variable
//             ^ reference.call

type tier = 'small' | 'large'
//   ^ definition.type

func boxName(base string) string => '${base}-box'
//   ^ definition.function

resource box 'Demo.Store/boxes@2024-01-01' = {
//       ^ definition.class
  name: boxName(prefix)
  //    ^ reference.call
}

module network './network.bicep' = {
//     ^ definition.module
  name: 'network'
}

output boxId string = box.id
//     ^ definition.constant
