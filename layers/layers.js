var wms_layers = [];


        var lyr_GoogleSatellite_0 = new ol.layer.Tile({
            'title': 'Google Satellite',
            'opacity': 1.000000,
            
            
            source: new ol.source.XYZ({
            attributions: '<a href="https://www.google.at/permissions/geoguidelines/attr-guide.html">Map data ©2015 Google</a>',
                url: 'https://mt1.google.com/vt/lyrs=s&x={x}&y={y}&z={z}'
            })
        });
var format_batas_desacopy_1 = new ol.format.GeoJSON();
var features_batas_desacopy_1 = format_batas_desacopy_1.readFeatures(json_batas_desacopy_1, 
            {dataProjection: 'EPSG:4326', featureProjection: 'EPSG:3857'});
var jsonSource_batas_desacopy_1 = new ol.source.Vector({
    attributions: ' ',
});
jsonSource_batas_desacopy_1.addFeatures(features_batas_desacopy_1);
var lyr_batas_desacopy_1 = new ol.layer.Vector({
                declutter: false,
                source:jsonSource_batas_desacopy_1, 
                style: style_batas_desacopy_1,
                popuplayertitle: 'batas_desa copy',
                interactive: true,
                title: 'batas_desa copy'
            });
var format_batas_desa_2 = new ol.format.GeoJSON();
var features_batas_desa_2 = format_batas_desa_2.readFeatures(json_batas_desa_2, 
            {dataProjection: 'EPSG:4326', featureProjection: 'EPSG:3857'});
var jsonSource_batas_desa_2 = new ol.source.Vector({
    attributions: ' ',
});
jsonSource_batas_desa_2.addFeatures(features_batas_desa_2);
var lyr_batas_desa_2 = new ol.layer.Vector({
                declutter: false,
                source:jsonSource_batas_desa_2, 
                style: style_batas_desa_2,
                popuplayertitle: 'batas_desa',
                interactive: true,
                title: '<img src="styles/legend/batas_desa_2.png" /> batas_desa'
            });
var format_fasilitas_3 = new ol.format.GeoJSON();
var features_fasilitas_3 = format_fasilitas_3.readFeatures(json_fasilitas_3, 
            {dataProjection: 'EPSG:4326', featureProjection: 'EPSG:3857'});
var jsonSource_fasilitas_3 = new ol.source.Vector({
    attributions: ' ',
});
jsonSource_fasilitas_3.addFeatures(features_fasilitas_3);
var lyr_fasilitas_3 = new ol.layer.Vector({
                declutter: false,
                source:jsonSource_fasilitas_3, 
                style: style_fasilitas_3,
                popuplayertitle: 'fasilitas',
                interactive: true,
    title: 'fasilitas<br />\
    <img src="styles/legend/fasilitas_3_0.png" /> Kantor<br />\
    <img src="styles/legend/fasilitas_3_1.png" /> Kantor Camat<br />\
    <img src="styles/legend/fasilitas_3_2.png" /> Kantor Desa<br />\
    <img src="styles/legend/fasilitas_3_3.png" /> Koperasi<br />\
    <img src="styles/legend/fasilitas_3_4.png" /> PLN<br />\
    <img src="styles/legend/fasilitas_3_5.png" /> PUSKESMAS<br />\
    <img src="styles/legend/fasilitas_3_6.png" /> Pustu<br />\
    <img src="styles/legend/fasilitas_3_7.png" /> Sekolah<br />\
    <img src="styles/legend/fasilitas_3_8.png" /> SEKOLAH<br />\
    <img src="styles/legend/fasilitas_3_9.png" /> Tempat ibadah<br />\
    <img src="styles/legend/fasilitas_3_10.png" /> Tempat Ibadah<br />\
    <img src="styles/legend/fasilitas_3_11.png" /> Wisata alam<br />\
    <img src="styles/legend/fasilitas_3_12.png" /> Polsek Polen<br />\
    <img src="styles/legend/fasilitas_3_13.png" /> Polisi<br />\
    <img src="styles/legend/fasilitas_3_14.png" /> <br />' });

lyr_GoogleSatellite_0.setVisible(true);lyr_batas_desacopy_1.setVisible(true);lyr_batas_desa_2.setVisible(true);lyr_fasilitas_3.setVisible(true);
var layersList = [lyr_GoogleSatellite_0,lyr_batas_desacopy_1,lyr_batas_desa_2,lyr_fasilitas_3];
lyr_batas_desacopy_1.set('fieldAliases', {'id': 'id', });
lyr_batas_desa_2.set('fieldAliases', {'id': 'id', });
lyr_fasilitas_3.set('fieldAliases', {'id': 'id', 'nama': 'nama', 'jenis': 'jenis', 'keterangan': 'keterangan', 'foto': 'Foto', });
lyr_batas_desacopy_1.set('fieldImages', {'id': 'TextEdit', });
lyr_batas_desa_2.set('fieldImages', {'id': 'TextEdit', });
lyr_fasilitas_3.set('fieldImages', {'id': 'TextEdit', 'nama': 'TextEdit', 'jenis': 'TextEdit', 'keterangan': 'TextEdit', 'foto': 'ExternalResource', });
lyr_batas_desacopy_1.set('fieldLabels', {'id': 'no label', });
lyr_batas_desa_2.set('fieldLabels', {'id': 'no label', });
lyr_fasilitas_3.set('fieldLabels', {'id': 'no label', 'nama': 'no label', 'jenis': 'no label', 'keterangan': 'no label', 'foto': 'inline label - visible with data', });
lyr_fasilitas_3.on('precompose', function(evt) {
    evt.context.globalCompositeOperation = 'normal';
});