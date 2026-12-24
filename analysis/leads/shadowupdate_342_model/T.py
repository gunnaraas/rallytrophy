import os,re,sys,subprocess,difflib,collections,shutil
sys.path[:0]=[os.environ['RT_WS']+'-scratch']   # RT_WS: a workspace made by tools/mkws.sh
import H
R=H.W; X=H.X; A=H.A; sym=H.SYM; SO=H.SOE; V3=H.V3; base=H.Esrc
