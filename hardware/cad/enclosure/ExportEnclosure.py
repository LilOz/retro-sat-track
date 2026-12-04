import adsk.core, adsk.fusion, os, json
OUT = os.path.join(os.path.expanduser('~'), 'orbit-enclosure')

def run(_context: str):
    app=adsk.core.Application.get(); d=adsk.fusion.Design.cast(app.activeProduct); root=d.rootComponent
    occ={o.component.name:o for o in root.occurrences}
    assert '02 Ivory shell' in occ and '03 Ivory USB rear cover' in occ, 'Open the ORBIT enclosure assembly'
    excluded=('W01','W02','H01')
    rigid=[(n,o) for n,o in occ.items() if not n.startswith(excluded)]
    collisions=[]
    checks=0
    for i,(name,a) in enumerate(rigid):
        for other,b in rigid[i+1:]:
            p=a.boundingBox;q=b.boundingBox
            if all(min(getattr(p.maxPoint,k),getattr(q.maxPoint,k))-max(getattr(p.minPoint,k),getattr(q.minPoint,k))>0.0001 for k in ['x','y','z']):
                objects=adsk.core.ObjectCollection.create();objects.add(a);objects.add(b)
                results=d.analyzeInterference(d.createInterferenceInput(objects));checks+=1
                if results and results.count:collisions.append({'a':name,'b':other,'count':results.count})
    report={'rigid_component_count':len(rigid),'narrow_phase_pair_checks':checks,'collisions':collisions,'excluded_flexible_references':list(excluded)}
    os.makedirs(OUT,exist_ok=True)
    with open(os.path.join(OUT,'interference.json'),'w') as f:json.dump(report,f,indent=2)
    print(json.dumps(report))
    assert not collisions,json.dumps(collisions)
    printable=[o.component for name,o in occ.items() if name[:2].isdigit()]
    for c in printable:assert c.bRepBodies.count==1 and c.bRepBodies.item(0).isSolid,c.name
    m=d.exportManager;os.makedirs(OUT,exist_ok=True)
    for c in printable:
        slug=c.name.replace(' ','-')
        assert m.execute(m.createSTEPExportOptions(os.path.join(OUT,slug+'.step'),c))
        opt=m.createSTLExportOptions(c,os.path.join(OUT,slug+'.stl'));opt.meshRefinement=adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
        assert m.execute(opt)
    shell=occ['02 Ivory shell'];rear=occ['03 Ivory USB rear cover']
    def visible(o,value):
        o.isLightBulbOn=value
        for b in o.component.bRepBodies:b.isLightBulbOn=value
    visible(shell,False);visible(rear,False)
    camera=app.activeViewport.camera;camera.eye=adsk.core.Point3D.create(23,18,32);camera.target=adsk.core.Point3D.create(6.75,8.75,4);camera.upVector=adsk.core.Vector3D.create(0,1,0);app.activeViewport.camera=camera;app.activeViewport.fit()
    assert app.activeViewport.saveAsImageFile(os.path.join(OUT,'ORBIT-internals.png'),1600,1200)
    assert m.execute(m.createFusionArchiveExportOptions(os.path.join(OUT,'ORBIT-inspection.f3d')))
    visible(shell,True);visible(rear,True)
    camera=app.activeViewport.camera;camera.eye=adsk.core.Point3D.create(22,20,-28);camera.target=adsk.core.Point3D.create(6.75,8.75,4);camera.upVector=adsk.core.Vector3D.create(0,1,0);app.activeViewport.camera=camera;app.activeViewport.fit()
    assert app.activeViewport.saveAsImageFile(os.path.join(OUT,'ORBIT.png'),1600,1200)
    assert m.execute(m.createFusionArchiveExportOptions(os.path.join(OUT,'ORBIT.f3d')))
    assert m.execute(m.createSTEPExportOptions(os.path.join(OUT,'ORBIT-assembly.step')))
    issues=[d.timeline.item(i).errorOrWarningMessage for i in range(d.timeline.count) if d.timeline.item(i).healthState!=adsk.fusion.FeatureHealthStates.HealthyFeatureHealthState]
    assert not issues,str(issues)
    report={'document':app.activeDocument.name,'timeline_features':d.timeline.count,'issues':issues,'printable_component_count':len(printable),'rigid_interferences':collisions,'rigid_component_count':len(rigid),'narrow_phase_pair_checks':checks,'excluded_flexible_references':list(excluded),'limitations':['MSP3525 family XY drawing; delivered SKU, stack, controller and cable fit provisional','No physical fit, electrical, thermal or runtime validation'],'assembled_shell_visible':True}
    with open(os.path.join(OUT,'validation.json'),'w') as f:json.dump(report,f,indent=2)
    print(json.dumps(report))
